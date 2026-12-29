// SPDX-License-Identifier: GPL-2.0-only
/*
 * TFA9873 speaker amplifiers of the Nothing Phone (3a) Pro, minimal and distrustful.
 *
 * The TFA9873 has no DSP: stock Android protects the speakers in the ADSP. That is not available
 * here, so this driver only runs the amplifier when the protected q6apm-dai.ko feeds it, always
 * with the boost converter off, and never with settings from user space. There is no volume, no
 * profile, no register write interface and no firmware container.
 *
 *   idle            reset line asserted: the chip cannot do anything, whatever is on I2C
 *   stream prepared reset released, configured with the output stage off, settings read back
 *   stream running  only with allow_start=1 and a059p_spkprot_ready() == 0; status is polled, any
 *                   fault, max_on_ms, or allow_start=0 ends it; a fault is remembered until the
 *                   module is reloaded
 *
 * allow_start can be changed at runtime because the card cannot be reloaded: the ADSP keeps the
 * shared memory of the first one and refuses the next.
 *
 * Register sequence and field meanings:
 *   - tfa9873_specific() of the NXP/Goodix tfa98xx driver, GPL-2.0, Copyright 2014-2020 NXP
 *     Semiconductors, 2020 GOODIX, as published by Nothing (android_kernel_msm-6.1_nothing_sm7635);
 *   - src/epi_tfa9873.cxx and TFA9873_HW_SPEC.md of github.com/frost-1256/spacewar-audio (MIT),
 *     which drives the same silicon revision on the Phone (1), "receiver" profile.
 * Neither has been confirmed on the A059P yet.
 */
#include <linux/bitfield.h>
#include <linux/delay.h>
#include <linux/gpio/consumer.h>
#include <linux/i2c.h>
#include <linux/module.h>
#include <linux/mutex.h>
#include <linux/workqueue.h>
#include <sound/pcm_params.h>
#include <sound/soc.h>
#include "spkprot_kapi.h"

static bool allow_start;
module_param(allow_start, bool, 0644);
MODULE_PARM_DESC(allow_start,
		 "Allow the amplifiers to be powered up (default: N). Root can change it while the card is loaded; N also ends a running stream's output");

static unsigned int max_on_ms = 1500;
module_param(max_on_ms, uint, 0644);
MODULE_PARM_DESC(max_on_ms, "Switch off after this time in one stream, 0: no limit (default: 1500). A change counts from the next stream");

static bool lpm1_sweep;
module_param(lpm1_sweep, bool, 0644);
MODULE_PARM_DESC(lpm1_sweep, "Diagnosis: step through the four low power modes during a stream and log the sensors (default: N)");

#define TFA_REVISION		0x0b73

#define TFA_SYS_CTRL0		0x00
#define  TFA_PWDN		BIT(0)
#define  TFA_I2CR		BIT(1)
#define  TFA_AMPE		BIT(3)
#define  TFA_DCA		BIT(4)
#define TFA_SYS_CTRL1		0x01
#define  TFA_MANSCONF		BIT(2)
#define TFA_REV			0x03
#define TFA_HIDDEN		0x0f
#define TFA_STATUS0		0x10
#define  TFA_OTDS		BIT(2)	/* 0: over temperature */
#define  TFA_OCDS		BIT(3)	/* 1: amplifier over current */
#define  TFA_UVDS		BIT(4)	/* 0: under voltage */
#define  TFA_MANALARM		BIT(5)
#define  TFA_CLKS		BIT(6)
#define  TFA_NOCLK		BIT(8)
#define  TFA_TDMERR		BIT(10)
#define TFA_STATUS1		0x11
#define TFA_STATUS3		0x13
#define  TFA_OVDS		BIT(8)	/* 0: over voltage */
#define TFA_TEMPS		0x16
#define TFA_VDDPS		0x17
#define TFA_KEY1		0xa0
#define TFA_KEY2		0xa1
#define TFA_KEY1_SEED		0xfb

#define TFA_MAX_TEMP		60	/* die, degrees C */
/*
 * Supply of the output stage. With the boost converter off it is the battery, 4.5 V at most;
 * anything above means that the converter runs.
 */
#define TFA_MAX_VDDP_MV		5000
#define TFA_MIN_VDDP_MV		2800	/* less is no measurement: the phone would be off */
#define TFA_BLIND_POLLS		4	/* so many in a row without a measurement end the output */
#define TFA_POLL_MS		50

struct tfa_field {
	u8 reg;
	u16 mask;
	u16 val;
};

/* Whole registers, revision 0x0b73 "optimal settings" of the NXP driver. */
static const struct { u8 reg; u16 val; } tfa_silicon[] = {
	{ 0x02, 0x0628 }, { 0x61, 0x0183 }, { 0x63, 0x005a }, { 0x6f, 0x0082 }, { 0x70, 0xa3eb },
	{ 0x73, 0x0187 }, { 0x83, 0x071c }, { 0x85, 0x0380 }, { 0xd5, 0x004d },
};

/* Fields, in this order, then read back. The slot is added per chip. */
static const struct tfa_field tfa_config[] = {
	{ 0x04, BIT(8), 0 },				/* FSSYNCEN */
	{ 0x20, GENMASK(15, 12), 2 << 12 },		/* TDMNBCK: 64 bit clocks per frame */
	{ 0x20, GENMASK(4, 1), 1 << 1 },		/* TDMSLOTS: 2 */
	{ 0x21, GENMASK(8, 4), 31 << 4 },		/* TDMSLLN: 32 bit */
	{ 0x22, GENMASK(6, 2), 31 << 2 },		/* TDMSSIZE: 32 bit */
	/*
	 * Sense data on SD0 as in the stock container. Nobody listens there, but the same path carries
	 * battery voltage, temperature and VDDP, and with it off 0x16 and 0x17 never showed a value.
	 */
	{ 0x68, GENMASK(2, 0), 3 },			/* TDMSRCMAP */
	{ 0x68, GENMASK(4, 3), 1 << 3 },		/* TDMSRCAS */
	{ 0x68, GENMASK(6, 5), 2 << 5 },		/* TDMSRCBS */
	{ 0x23, BIT(3) | BIT(4), BIT(3) },		/* TDMCSE on, TDMVSE off */
	{ 0x02, GENMASK(3, 0), 8 },			/* AUDFS: 48 kHz */
	{ 0x02, BIT(4), BIT(4) },			/* INPLEV: input attenuated ("receiver") */
	{ 0x5f, GENMASK(9, 6), 15 << 6 },		/* TDMSPKG: goes with INPLEV=1 */
	/*
	 * PWMFREQ: 1 as after a reset and in the stock "speaker" profile, not the 0 of "receiver". The
	 * vendor driver reads the battery voltage only with 1, and only outside low power mode 1.
	 */
	{ 0x59, BIT(0), 1 },
	{ 0x60, GENMASK(15, 14), 0 },			/* IPM */
	{ 0x62, GENMASK(15, 14), 3 << 14 },		/* LNMODE, "receiver" */
	/*
	 * LPM1MODE. With 0, the stock value, the chip stays in low power mode 1 at our levels and measures
	 * neither temperature nor supply. 1 and 2 keep it out of there, 3 does not (measured on a Pro).
	 */
	{ 0x64, GENMASK(15, 14), 1 << 14 },
	{ 0x01, TFA_MANSCONF, 0 },			/* not yet configured */
	{ TFA_SYS_CTRL0, TFA_PWDN | TFA_AMPE | TFA_DCA, TFA_PWDN },
};

static const u8 tfa_dump_regs[] = {
	0x00, 0x01, 0x02, 0x03, 0x04, 0x10, 0x11, 0x13, 0x14, 0x15, 0x16, 0x17, 0x20, 0x21, 0x22,
	0x23, 0x26, 0x27, 0x52, 0x59, 0x5f, 0x60, 0x62, 0x64, 0x68, 0x6e, 0x70, 0x73, 0x74, 0x76,
};

struct tfa {
	struct i2c_client *i2c;
	struct gpio_desc *reset;
	struct mutex lock;		/* everything below and the register sequences */
	struct delayed_work poll;
	u8 slot;
	bool configured;		/* reset released, settings verified */
	bool on;
	bool faulted;
	unsigned long started;		/* jiffies */
	unsigned int max_ms;
	/* of the last run, for the status file */
	u16 first0, last0, sticky0, last1, last3;
	int max_temp, max_vddp;
	unsigned int polls, on_ms, blind;
	char why[48];
};

static int tfa_read(struct tfa *tfa, u8 reg, u16 *val)
{
	int ret = i2c_smbus_read_word_swapped(tfa->i2c, reg);

	if (ret < 0)
		return ret;
	*val = ret;
	return 0;
}

static int tfa_write(struct tfa *tfa, u8 reg, u16 val)
{
	/* 0xa2..0xa8 program one-time memory, 0xf0.. is its shadow */
	if ((reg >= 0xa2 && reg <= 0xa8) || reg >= 0xf0)
		return -EPERM;
	/* the boost converter stays off, whoever calls */
	if (reg == TFA_SYS_CTRL0 && (val & TFA_DCA))
		return -EPERM;
	return i2c_smbus_write_word_swapped(tfa->i2c, reg, val);
}

static int tfa_update(struct tfa *tfa, u8 reg, u16 mask, u16 val)
{
	u16 old;
	int ret = tfa_read(tfa, reg, &old);

	if (ret)
		return ret;
	return tfa_write(tfa, reg, (old & ~mask) | val);
}

/* The hard stop. Needs no I2C and cannot fail. */
static void tfa_assert_reset(struct tfa *tfa)
{
	gpiod_set_value_cansleep(tfa->reset, 1);
	tfa->configured = false;
	tfa->on = false;
}

static void tfa_off(struct tfa *tfa, const char *why)
{
	int ret, i;
	u16 v;

	if (tfa->on) {
		tfa->on_ms = jiffies_to_msecs(jiffies - tfa->started);
		/* PWDN first: the chip ramps the output down by itself */
		ret = tfa_update(tfa, TFA_SYS_CTRL0, TFA_PWDN, TFA_PWDN);
		for (i = 0; !ret && i < 5; i++) {
			usleep_range(2000, 2500);
			ret = tfa_read(tfa, TFA_STATUS1, &v);
			if (!ret && !(v & BIT(15)))	/* AREFS */
				break;
		}
		strscpy(tfa->why, why, sizeof(tfa->why));
		dev_info(&tfa->i2c->dev, "off after %u ms: %s\n", tfa->on_ms, why);
	}
	tfa_assert_reset(tfa);
}

static void tfa_fault(struct tfa *tfa, const char *why)
{
	static const u8 regs[] = { 0x14, 0x20, 0x21, 0x22, 0x23, 0x26, 0x27 };
	u16 v[ARRAY_SIZE(regs)] = {};
	int i;

	/*
	 * The reset erases the evidence, so read it before, but only for a TDM error and with the output
	 * stage off: no other fault may wait for this, nor for a bus that hangs.
	 */
	if ((tfa->last0 & TFA_TDMERR) && !tfa_update(tfa, TFA_SYS_CTRL0, TFA_PWDN, TFA_PWDN)) {
		for (i = 0; i < ARRAY_SIZE(regs); i++)
			if (tfa_read(tfa, regs[i], &v[i]))
				break;
		dev_err(&tfa->i2c->dev,
			"TDM state %04x, registers 20-23 26 27: %04x %04x %04x %04x %04x %04x\n",
			v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
	}
	dev_err(&tfa->i2c->dev,
		"FAULT %s: status %04x %04x %04x, %d C, %d mV; staying off until reloaded\n",
		why, tfa->last0, tfa->last1, tfa->last3, tfa->max_temp, tfa->max_vddp);
	tfa->faulted = true;
	tfa_off(tfa, why);
	strscpy(tfa->why, why, sizeof(tfa->why));
}

/*
 * Register 0x26 as in the stock container: the speaker (TDMSPKS) and the current sense (TDMCSS) in the
 * chip's own slot, the second sink (TDMDCS) in the other one. With only TDMSPKS set, 0x35 reported a
 * TDM error at once and 0x34 did not.
 */
static u16 tfa_slots(struct tfa *tfa, u16 old)
{
	u16 own = tfa->slot, other = !tfa->slot;

	return (old & GENMASK(11, 8)) | own << 12 | other << 4 | own;
}

/* Reset released -> configured, powered down, verified. */
static int tfa_configure(struct tfa *tfa)
{
	struct device *dev = &tfa->i2c->dev;
	u16 val, want, por26 = 0;
	int ret, i;

	tfa_assert_reset(tfa);
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(tfa->reset, 0);
	usleep_range(10000, 11000);

	ret = tfa_read(tfa, TFA_REV, &val);
	if (ret)
		goto err;
	if (val != TFA_REVISION) {
		dev_err(dev, "revision %04x, expected %04x\n", val, TFA_REVISION);
		ret = -ENODEV;
		goto err;
	}

	ret = tfa_write(tfa, TFA_SYS_CTRL0, TFA_I2CR | TFA_PWDN);
	/*
	 * The chip drops I2C writes for a while after this. 5 ms as in "ASoC: codecs: tfa9865: Add
	 * TFA9873 and TFA9874" v3; only tfa_config[] is read back, tfa_silicon[] would be lost silently.
	 */
	usleep_range(5000, 6000);
	/* off while the settings are incomplete */
	ret = ret ?: tfa_update(tfa, TFA_SYS_CTRL0, TFA_PWDN | TFA_AMPE | TFA_DCA, TFA_PWDN);

	/* the hidden registers need both keys; the next reset locks them again */
	ret = ret ?: tfa_write(tfa, TFA_HIDDEN, 0x5a6b);
	ret = ret ?: tfa_read(tfa, TFA_KEY1_SEED, &val);
	ret = ret ?: tfa_write(tfa, TFA_KEY1, val ^ 0x5a);
	ret = ret ?: tfa_write(tfa, TFA_HIDDEN, 0x5a6b);
	ret = ret ?: tfa_write(tfa, TFA_KEY2, 0x5a);
	for (i = 0; !ret && i < ARRAY_SIZE(tfa_silicon); i++)
		ret = tfa_write(tfa, tfa_silicon[i].reg, tfa_silicon[i].val);
	for (i = 0; !ret && i < ARRAY_SIZE(tfa_config); i++)
		ret = tfa_update(tfa, tfa_config[i].reg, tfa_config[i].mask, tfa_config[i].val);
	ret = ret ?: tfa_read(tfa, 0x26, &por26);
	ret = ret ?: tfa_write(tfa, 0x26, tfa_slots(tfa, por26));
	ret = ret ?: tfa_update(tfa, 0x27, GENMASK(3, 0), !tfa->slot);	/* TDMVSS */
	if (ret)
		goto err;

	for (i = 0; i < ARRAY_SIZE(tfa_config); i++) {
		ret = tfa_read(tfa, tfa_config[i].reg, &val);
		if (ret)
			goto err;
		want = tfa_config[i].val;
		if ((val & tfa_config[i].mask) != want) {
			dev_err(dev, "register %02x is %04x, wanted %04x in %04x\n",
				tfa_config[i].reg, val, want, tfa_config[i].mask);
			ret = -EIO;
			goto err;
		}
	}
	ret = tfa_read(tfa, 0x26, &val);
	if (!ret && val != tfa_slots(tfa, por26))
		ret = -EIO;
	ret = ret ?: tfa_read(tfa, 0x27, &val);
	if (!ret && (val & GENMASK(3, 0)) != !tfa->slot)
		ret = -EIO;
	if (ret)
		goto err;
	dev_info(dev, "configured, slots %04x (after reset %04x)\n", tfa_slots(tfa, por26), por26);

	tfa->configured = true;
	return 0;
err:
	dev_err(dev, "not configured: %d\n", ret);
	tfa_assert_reset(tfa);
	return ret;
}

/* Reads the status registers. A reason to stop, or NULL. */
static const char *tfa_check(struct tfa *tfa)
{
	u16 ctrl, s0, s1, s3, temp, vddp;
	int t, mv;

	if (tfa_read(tfa, TFA_STATUS0, &s0) || tfa_read(tfa, TFA_STATUS1, &s1) ||
	    tfa_read(tfa, TFA_STATUS3, &s3) || tfa_read(tfa, TFA_TEMPS, &temp) ||
	    tfa_read(tfa, TFA_VDDPS, &vddp) || tfa_read(tfa, TFA_SYS_CTRL0, &ctrl))
		return "I2C error";

	tfa->last0 = s0;
	tfa->last1 = s1;
	tfa->last3 = s3;
	/* fault bits collected in one polarity: 1 is bad */
	tfa->sticky0 |= (s0 ^ (TFA_OTDS | TFA_UVDS)) & (TFA_OTDS | TFA_OCDS | TFA_UVDS |
							TFA_MANALARM | TFA_NOCLK | TFA_TDMERR);
	t = sign_extend32(temp & GENMASK(8, 0), 8);
	tfa->max_temp = max(tfa->max_temp, t);
	mv = (vddp & GENMASK(9, 0)) * 13000 / 1023;
	tfa->max_vddp = max(tfa->max_vddp, mv);
	tfa->blind = mv < TFA_MIN_VDDP_MV || t < -40 ? tfa->blind + 1 : 0;

	if (!(s0 & TFA_OTDS))
		return "over temperature";
	if (s0 & TFA_OCDS)
		return "amplifier over current";
	if (!(s0 & TFA_UVDS))
		return "under voltage";
	if (s0 & TFA_MANALARM)
		return "device manager alarm";
	if (s0 & TFA_NOCLK || !(s0 & TFA_CLKS))
		return "bit clock lost";
	if (s0 & TFA_TDMERR)
		return "TDM error";
	if (!(s3 & TFA_OVDS))
		return "over voltage";
	if (t > TFA_MAX_TEMP)
		return "die too warm";
	if ((ctrl & TFA_DCA) || tfa->max_vddp > TFA_MAX_VDDP_MV)
		return "boost converter is on";
	if ((ctrl & TFA_PWDN) || !(ctrl & TFA_AMPE))
		return "changed from outside";
	return NULL;
}

static int tfa_on(struct tfa *tfa)
{
	struct device *dev = &tfa->i2c->dev;
	const char *why;
	u16 val = 0;
	int ret, i;

	if (!allow_start) {
		dev_info(dev, "stream started, amplifier stays off (allow_start=0)\n");
		return -EPERM;
	}
	if (tfa->faulted || !tfa->configured)
		return -EIO;
	ret = a059p_spkprot_ready();
	if (ret) {
		dev_err(dev, "no protected stream (%d), amplifier stays off\n", ret);
		return ret;
	}

	tfa->first0 = tfa->last0 = tfa->last1 = tfa->last3 = tfa->sticky0 = 0;
	tfa->max_temp = -273;
	tfa->max_vddp = 0;
	tfa->polls = 0;
	tfa->blind = 0;
	tfa->max_ms = max_on_ms;
	tfa->started = jiffies;
	tfa->on = true;		/* from here on every way out goes through tfa_off() */

	/* the protection is per stream; this is the last look before the output stage */
	ret = tfa_update(tfa, 0x01, TFA_MANSCONF, TFA_MANSCONF);
	ret = ret ?: tfa_update(tfa, TFA_SYS_CTRL0, TFA_PWDN | TFA_AMPE | TFA_DCA, 0);
	for (i = 0; !ret && i < 20; i++) {
		ret = tfa_read(tfa, TFA_STATUS0, &val);
		if (val & TFA_CLKS)
			break;
		usleep_range(5000, 5500);
	}
	if (ret || !(val & TFA_CLKS)) {
		tfa->last0 = val;
		tfa_off(tfa, ret ? "I2C error" : "no bit clock");
		return ret ?: -ETIMEDOUT;
	}
	tfa->first0 = val;	/* this read has cleared what the power-up left behind */
	ret = tfa_update(tfa, TFA_SYS_CTRL0, TFA_AMPE | TFA_DCA, TFA_AMPE);
	if (ret) {
		tfa_off(tfa, "I2C error");
		return ret;
	}
	usleep_range(2000, 2500);
	why = tfa_check(tfa);
	if (why) {
		tfa_fault(tfa, why);
		return -EIO;
	}
	dev_info(dev, "on, status %04x %04x, %d mV, %d C\n", tfa->last0, tfa->last1,
		 tfa->max_vddp, tfa->max_temp);
	schedule_delayed_work(&tfa->poll, msecs_to_jiffies(TFA_POLL_MS));
	return 0;
}

/* Four polls (200 ms) in each mode. The next stream starts with a reset, so nothing of it stays. */
static void tfa_sweep(struct tfa *tfa)
{
	static const u8 regs[] = { 0x59, 0x64, 0x6e, 0x13, 0x15, 0x16, 0x17 };
	u16 v[ARRAY_SIZE(regs)] = {};
	int i;

	if (!lpm1_sweep || tfa->polls % 4 || tfa->polls > 16)
		return;
	for (i = 0; i < ARRAY_SIZE(regs); i++)
		if (tfa_read(tfa, regs[i], &v[i]))
			return;
	dev_info(&tfa->i2c->dev, "low power mode setting %u: 59 %04x 64 %04x 6e %04x 13 %04x, battery %04x temperature %04x vddp %04x\n",
		 v[1] >> 14, v[0], v[1], v[2], v[3], v[4], v[5], v[6]);
	if (tfa->polls < 16)
		tfa_update(tfa, 0x64, GENMASK(15, 14), tfa->polls / 4 << 14);
}

static void tfa_poll(struct work_struct *work)
{
	struct tfa *tfa = container_of(work, struct tfa, poll.work);
	const char *why;

	mutex_lock(&tfa->lock);
	if (tfa->on) {
		tfa->polls++;
		why = tfa_check(tfa);
		if (why)
			tfa_fault(tfa, why);
		else if (a059p_spkprot_ready())
			tfa_off(tfa, "protected stream gone");
		else if (!allow_start)
			tfa_off(tfa, "allow_start=0");
		else if (tfa->blind >= TFA_BLIND_POLLS && !lpm1_sweep)
			tfa_off(tfa, "no temperature or supply reading");
		else if (tfa->max_ms && time_after(jiffies, tfa->started +
						   msecs_to_jiffies(tfa->max_ms)))
			tfa_off(tfa, "max_on_ms");
		else {
			tfa_sweep(tfa);
			schedule_delayed_work(&tfa->poll, msecs_to_jiffies(TFA_POLL_MS));
		}
	}
	mutex_unlock(&tfa->lock);
}

static int tfa_dai_hw_params(struct snd_pcm_substream *substream, struct snd_pcm_hw_params *params,
			     struct snd_soc_dai *dai)
{
	/* the TDM settings above are for exactly this */
	if (params_rate(params) != 48000 || params_format(params) != SNDRV_PCM_FORMAT_S32_LE)
		return -EINVAL;
	return 0;
}

static int tfa_dai_prepare(struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
	struct tfa *tfa = snd_soc_component_get_drvdata(dai->component);
	int ret = 0;

	mutex_lock(&tfa->lock);
	tfa_off(tfa, "prepare");
	/* without permission the chip does not even leave reset */
	if (allow_start && !tfa->faulted)
		ret = tfa_configure(tfa);
	mutex_unlock(&tfa->lock);
	return ret;
}

/* At the trigger: the bit clock runs since prepare, and it still runs when a stream stops. */
static int tfa_dai_mute(struct snd_soc_dai *dai, int mute, int stream)
{
	struct tfa *tfa = snd_soc_component_get_drvdata(dai->component);
	int ret = 0;

	mutex_lock(&tfa->lock);
	if (mute)
		tfa_off(tfa, "stream stopped");
	else if (!tfa->on)
		ret = tfa_on(tfa);
	mutex_unlock(&tfa->lock);
	return ret;
}

static void tfa_dai_shutdown(struct snd_pcm_substream *substream, struct snd_soc_dai *dai)
{
	struct tfa *tfa = snd_soc_component_get_drvdata(dai->component);

	mutex_lock(&tfa->lock);
	tfa_off(tfa, "stream closed");
	mutex_unlock(&tfa->lock);
	cancel_delayed_work_sync(&tfa->poll);
}

static const struct snd_soc_dai_ops tfa_dai_ops = {
	.hw_params = tfa_dai_hw_params,
	.prepare = tfa_dai_prepare,
	.mute_stream = tfa_dai_mute,
	.shutdown = tfa_dai_shutdown,
	.no_capture_mute = 1,
	.mute_unmute_on_trigger = 1,
};

static struct snd_soc_dai_driver tfa_dai = {
	.name = "a059p-tfa9873",
	.playback = {
		.stream_name = "Amp Playback",
		.channels_min = 2,
		.channels_max = 2,
		.rates = SNDRV_PCM_RATE_48000,
		.formats = SNDRV_PCM_FMTBIT_S32_LE,
	},
	.ops = &tfa_dai_ops,
};

static const struct snd_soc_dapm_widget tfa_widgets[] = {
	SND_SOC_DAPM_OUTPUT("SPK"),
};

static const struct snd_soc_dapm_route tfa_routes[] = {
	{ "SPK", NULL, "Amp Playback" },
};

static const struct snd_soc_component_driver tfa_component = {
	.dapm_widgets = tfa_widgets,
	.num_dapm_widgets = ARRAY_SIZE(tfa_widgets),
	.dapm_routes = tfa_routes,
	.num_dapm_routes = ARRAY_SIZE(tfa_routes),
	/* no controls: nothing to turn up */
};

/* Read-only. Does not touch the chip unless it is configured. */
static ssize_t status_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	struct tfa *tfa = i2c_get_clientdata(to_i2c_client(dev));
	int n, i;
	u16 val;

	mutex_lock(&tfa->lock);
	n = sysfs_emit(buf,
		       "allow_start %d\nmax_on_ms %u\nstate %s\nfault %d\nlast_off %s\non_ms %u\n"
		       "polls %u\nfirst_status0 %04x\nstatus %04x %04x %04x\nfault_bits %04x\n"
		       "max_temp_c %d\nmax_vddp_mv %d\n",
		       allow_start, tfa->max_ms,
		       tfa->on ? "on" : tfa->configured ? "configured" : "reset", tfa->faulted,
		       tfa->why[0] ? tfa->why : "-", tfa->on_ms, tfa->polls, tfa->first0,
		       tfa->last0, tfa->last1, tfa->last3, tfa->sticky0, tfa->max_temp,
		       tfa->max_vddp);
	/* reading 0x10 clears it: leave that to the poll while the amplifier runs */
	for (i = 0; tfa->configured && i < ARRAY_SIZE(tfa_dump_regs); i++) {
		if (tfa->on && tfa_dump_regs[i] == TFA_STATUS0)
			continue;
		if (!tfa_read(tfa, tfa_dump_regs[i], &val))
			n += sysfs_emit_at(buf, n, "%02x %04x\n", tfa_dump_regs[i], val);
	}
	mutex_unlock(&tfa->lock);
	return n;
}
static DEVICE_ATTR_RO(status);

static struct attribute *tfa_attrs[] = {
	&dev_attr_status.attr,
	NULL,
};
ATTRIBUTE_GROUPS(tfa);

static int tfa_probe(struct i2c_client *i2c)
{
	struct device *dev = &i2c->dev;
	struct tfa *tfa;
	u16 rev;
	int ret;

	if (i2c->addr != 0x34 && i2c->addr != 0x35)
		return -EINVAL;
	tfa = devm_kzalloc(dev, sizeof(*tfa), GFP_KERNEL);
	if (!tfa)
		return -ENOMEM;
	tfa->i2c = i2c;
	tfa->slot = i2c->addr - 0x34;
	tfa->max_ms = max_on_ms;
	ret = devm_mutex_init(dev, &tfa->lock);
	if (ret)
		return ret;
	INIT_DELAYED_WORK(&tfa->poll, tfa_poll);
	i2c_set_clientdata(i2c, tfa);

	/* a pulse, whatever the bootloader did, then the only thing probe wants to know */
	tfa->reset = devm_gpiod_get(dev, "reset", GPIOD_OUT_HIGH);
	if (IS_ERR(tfa->reset))
		return dev_err_probe(dev, PTR_ERR(tfa->reset), "no reset line\n");
	usleep_range(10000, 11000);
	gpiod_set_value_cansleep(tfa->reset, 0);
	usleep_range(10000, 11000);
	ret = tfa_read(tfa, TFA_REV, &rev);
	tfa_assert_reset(tfa);
	if (ret)
		return dev_err_probe(dev, ret, "no answer\n");
	dev_info(dev, "revision %04x, held in reset, allow_start=%d max_on_ms=%u\n", rev,
		 allow_start, max_on_ms);
	if (rev != TFA_REVISION)
		return dev_err_probe(dev, -ENODEV, "not a TFA9873 %04x\n", TFA_REVISION);

	return devm_snd_soc_register_component(dev, &tfa_component, &tfa_dai, 1);
}

static void tfa_remove(struct i2c_client *i2c)
{
	struct tfa *tfa = i2c_get_clientdata(i2c);

	mutex_lock(&tfa->lock);
	tfa->faulted = true;	/* nothing may start it between here and the end of devres */
	tfa_off(tfa, "driver removed");
	mutex_unlock(&tfa->lock);
	cancel_delayed_work_sync(&tfa->poll);
}

static int tfa_suspend(struct device *dev)
{
	struct tfa *tfa = dev_get_drvdata(dev);

	mutex_lock(&tfa->lock);
	tfa_off(tfa, "suspend");
	mutex_unlock(&tfa->lock);
	cancel_delayed_work_sync(&tfa->poll);
	return 0;
}
static DEFINE_SIMPLE_DEV_PM_OPS(tfa_pm, tfa_suspend, NULL);

static const struct of_device_id tfa_of_match[] = {
	/* on purpose not "tfa,tfa98xx": the vendor driver must not find these nodes */
	{ .compatible = "nothing,a059p-tfa9873" },
	{ }
};
MODULE_DEVICE_TABLE(of, tfa_of_match);

static struct i2c_driver tfa_driver = {
	.driver = {
		.name = "a059p-tfa9873",
		.of_match_table = tfa_of_match,
		.dev_groups = tfa_groups,
		.pm = pm_sleep_ptr(&tfa_pm),
	},
	.probe = tfa_probe,
	.remove = tfa_remove,
	.shutdown = tfa_remove,
};
module_i2c_driver(tfa_driver);

MODULE_DESCRIPTION("TFA9873 speaker amplifiers of the Nothing Phone (3a) Pro, protected streams only");
MODULE_LICENSE("GPL");
