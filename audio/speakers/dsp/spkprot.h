/* SPDX-License-Identifier: GPL-2.0-only OR MIT */
/*
 * Speaker protection for the two micro speakers of the Nothing Phone (3a) Pro.
 *
 * One file for the kernel (q6apm-dai) and for the host tests, integer arithmetic only:
 *
 *   high-pass (4th order) -> peak limiter -> power governor -> fade-in -> clamp
 *
 * The chain of stages follows the idea of epi_protect.hxx in frost-1256/spacewar-audio (MIT), which
 * runs on the Phone (1). The code is new and its numbers are not taken over. The governor differs:
 * the gain is the inverse square root of the modelled load, so the long-term output power
 * converges to the rated power for any input, instead of being cut by at most 9 dB.
 *
 * It is a model. Nothing here measures the temperature or the excursion of a coil.
 *
 * Not locked: one caller at a time.
 */
#ifndef SPKPROT_H
#define SPKPROT_H

#ifdef __KERNEL__
#include <linux/build_bug.h>
#include <linux/string.h>
#include <linux/types.h>
#else
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
typedef int16_t s16;
typedef int32_t s32;
typedef int64_t s64;
typedef uint32_t u32;
typedef uint64_t u64;
#endif

#include "spkprot_limits.h"

/*
 * Tripwires for whoever edits the limits. The speakers have no published rating; known are the coils,
 * 5.9 and 6.0 ohm (R25C, written into the amplifiers at the factory), and that the stock settings drive
 * them with the boost converter on, which stays off here. -9 dBFS peak, -18 dBFS RMS and -6 dB in the
 * ADSP are 2.7 V peak and 0.15 W sustained at worst, the most there is without measuring the coil
 * temperature.
 */
_Static_assert(SPKPROT_PEAK < (1LL << SPKPROT_FS_BITS) / 1000 * 355, "peak ceiling above -9 dBFS");
_Static_assert(SPKPROT_PEAK_CDB <= -900 && SPKPROT_RMS_CDB <= -1800, "ceiling too high");
_Static_assert(SPKPROT_ADSP_GAIN > 0 && SPKPROT_ADSP_GAIN <= 0x1000, "ADSP gain above -6 dB");
/* (peak << gain bits) must fit into 63 bits */
_Static_assert(SPKPROT_PEAK < (1LL << (62 - SPKPROT_GAIN_BITS + 1)), "limiter overflow");
/* so must the mean square of the loudest signal << load bits, or the governor sees a cold coil */
_Static_assert((SPKPROT_PEAK >> SPKPROT_MS_SHIFT) * (SPKPROT_PEAK >> SPKPROT_MS_SHIFT) <
	       (1LL << (63 - SPKPROT_LOAD_BITS)), "load overflow");

#define SPKPROT_CHANNELS	2
#define SPKPROT_UNITY		(1LL << SPKPROT_GAIN_BITS)
#define SPKPROT_LOAD_ONE	(1LL << SPKPROT_LOAD_BITS)

struct spkprot_section {
	s64 x1, x2, y1, y2;
};

struct spkprot {
	/* the signal; forgotten at the start of a stream */
	struct spkprot_section hp[SPKPROT_CHANNELS][2];
	s64 limiter;		/* gain, <= unity */
	u32 hold;
	u32 ramp;		/* frames of fade-in done */
	/* the coils; survive a stream, see spkprot_idle() */
	s64 energy[SPKPROT_CHANNELS];
	u32 block;
	s64 load[SPKPROT_CHANNELS];	/* 1.0: rated power for ever */
	s64 governor, goal, step;	/* gain, <= unity */
	/* statistics since spkprot_init() */
	u64 frames;
	u64 limited;		/* frames the limiter had to act on */
	s64 max_out;		/* internal units */
	s64 max_load;
	s64 min_gain;
};

/* a * b >> shift, rounded down, without overflow in between */
static inline s64 spkprot_mul(s64 a, s64 b, int shift)
{
	return (s64)(((__int128)a * b) >> shift);
}

static inline s64 spkprot_abs(s64 v)
{
	return v < 0 ? -v : v;
}

static inline u64 spkprot_isqrt(u64 v)
{
	u64 root = 0, bit = 1ULL << 62;

	while (bit > v)
		bit >>= 2;
	while (bit) {
		if (v >= root + bit) {
			v -= root + bit;
			root = (root >> 1) + bit;
		} else {
			root >>= 1;
		}
		bit >>= 2;
	}
	return root;
}

static inline s64 spkprot_highpass(struct spkprot_section *f, s64 x)
{
	__int128 acc = (__int128)SPKPROT_B0 * (x - 2 * f->x1 + f->x2) -
		       (__int128)SPKPROT_A1 * f->y1 - (__int128)SPKPROT_A2 * f->y2;
	s64 y = (s64)((acc + (1LL << (SPKPROT_COEF_BITS - 1))) >> SPKPROT_COEF_BITS);

	f->x2 = f->x1;
	f->x1 = x;
	f->y2 = f->y1;
	f->y1 = y;
	return y;
}

/* Every SPKPROT_BLOCK frames: heat or cool the model, then set the gain for the next block. */
static inline void spkprot_end_block(struct spkprot *p)
{
	s64 hottest = 0;
	int c;

	for (c = 0; c < SPKPROT_CHANNELS; c++) {
		s64 ms = p->energy[c] / SPKPROT_BLOCK;
		s64 d = (ms << SPKPROT_LOAD_BITS) / SPKPROT_RATED_MS - p->load[c];

		p->load[c] += spkprot_mul(d, d > 0 ? SPKPROT_HEAT : SPKPROT_COOL, 31);
		p->energy[c] = 0;
		if (p->load[c] > hottest)
			hottest = p->load[c];
	}
	p->block = 0;
	if (hottest > p->max_load)
		p->max_load = hottest;

	p->governor = p->goal;
	p->goal = SPKPROT_UNITY;
	/* sqrt(1 / load): sqrt(2^62 / (load * 2^22)) is the gain with 20 bits */
	if (hottest > SPKPROT_LOAD_ONE)
		p->goal = (s64)spkprot_isqrt((1ULL << (40 + SPKPROT_LOAD_BITS)) / (u64)hottest) <<
			  (SPKPROT_GAIN_BITS - 20);
	p->step = (p->goal - p->governor) / SPKPROT_BLOCK;
}

/* One stereo frame in internal units, in place. |out| <= SPKPROT_PEAK, always. */
static inline void spkprot_frame(struct spkprot *p, s64 s[SPKPROT_CHANNELS])
{
	s64 peak = 0, gain;
	int c;

	for (c = 0; c < SPKPROT_CHANNELS; c++) {
		s[c] = spkprot_highpass(&p->hp[c][1], spkprot_highpass(&p->hp[c][0], s[c]));
		if (spkprot_abs(s[c]) > peak)
			peak = spkprot_abs(s[c]);
	}

	/* limiter: down at once, hold, then back exponentially; one gain for both channels */
	if (spkprot_mul(peak, p->limiter, SPKPROT_GAIN_BITS) >= SPKPROT_PEAK) {
		p->limiter = (SPKPROT_PEAK << SPKPROT_GAIN_BITS) / peak;
		p->hold = SPKPROT_HOLD;
		p->limited++;
	} else if (p->hold) {
		p->hold--;
	} else if (p->limiter < SPKPROT_UNITY) {
		p->limiter += spkprot_mul(SPKPROT_UNITY - p->limiter, SPKPROT_RELEASE, 31) + 1;
		if (p->limiter > SPKPROT_UNITY)
			p->limiter = SPKPROT_UNITY;
		/* the release step must not lift this very sample over the ceiling */
		if (peak && spkprot_mul(peak, p->limiter, SPKPROT_GAIN_BITS) > SPKPROT_PEAK)
			p->limiter = (SPKPROT_PEAK << SPKPROT_GAIN_BITS) / peak;
	}

	p->governor += p->step;
	gain = p->governor;
	if (p->ramp < SPKPROT_RAMP) {
		gain = gain * p->ramp / SPKPROT_RAMP;
		p->ramp++;
	}

	for (c = 0; c < SPKPROT_CHANNELS; c++) {
		s64 v = spkprot_mul(s[c], p->limiter, SPKPROT_GAIN_BITS), e;

		/* the load is that of the limited signal before the governor turns it down */
		e = spkprot_abs(v) >> SPKPROT_MS_SHIFT;
		p->energy[c] += e * e;

		v = spkprot_mul(v, gain, SPKPROT_GAIN_BITS);
		if (v > SPKPROT_PEAK)
			v = SPKPROT_PEAK;
		if (v < -SPKPROT_PEAK)
			v = -SPKPROT_PEAK;
		s[c] = v;
		if (spkprot_abs(v) > p->max_out)
			p->max_out = spkprot_abs(v);
	}
	gain = spkprot_mul(p->limiter, p->governor, SPKPROT_GAIN_BITS);
	if (gain < p->min_gain)
		p->min_gain = gain;
	p->frames++;
	if (++p->block >= SPKPROT_BLOCK)
		spkprot_end_block(p);
}

/* Cold coils, no signal, no statistics. Only when the driver loads. */
static inline void spkprot_init(struct spkprot *p)
{
	memset(p, 0, sizeof(*p));
	p->limiter = SPKPROT_UNITY;
	p->governor = SPKPROT_UNITY;
	p->goal = SPKPROT_UNITY;
	p->min_gain = SPKPROT_UNITY;
}

/* A new stream: forget the signal, not the heat. */
static inline void spkprot_restart(struct spkprot *p)
{
	memset(p->hp, 0, sizeof(p->hp));
	p->limiter = SPKPROT_UNITY;
	p->hold = 0;
	p->ramp = 0;
}

/* Nothing was played for this long: let the coils cool. */
static inline void spkprot_idle(struct spkprot *p, u64 ms)
{
	u64 blocks = ms * SPKPROT_RATE / 1000 / SPKPROT_BLOCK;

	/* 20 time constants */
	if (blocks > 12000)
		blocks = 12000;
	while (blocks--) {
		p->energy[0] = 0;
		p->energy[1] = 0;
		spkprot_end_block(p);
	}
	/* without a signal there is nothing to interpolate */
	p->governor = p->goal;
	p->step = 0;
}

/*
 * Interleaved stereo from src (what the application wrote) to dst (what the ADSP reads). The two
 * may not overlap. Each source sample is read once: the application can still write to src.
 * Conversion rounds towards zero, so it cannot pass the ceiling and silence is exactly zero.
 */
static inline void spkprot_process_s16(struct spkprot *p, s16 *dst, const s16 *src, u32 frames)
{
	s64 s[SPKPROT_CHANNELS];

	while (frames--) {
		s[0] = (s64)*(const volatile s16 *)src++ * (1LL << (SPKPROT_FS_BITS - 15));
		s[1] = (s64)*(const volatile s16 *)src++ * (1LL << (SPKPROT_FS_BITS - 15));
		spkprot_frame(p, s);
		*dst++ = (s16)(s[0] / (1LL << (SPKPROT_FS_BITS - 15)));
		*dst++ = (s16)(s[1] / (1LL << (SPKPROT_FS_BITS - 15)));
	}
}

/* 24 bits in the low part of 32; whatever the application left in the top byte is ignored. */
static inline s64 spkprot_load_s24(const s32 *src)
{
	u32 v = (u32)*(const volatile s32 *)src;

	return (s64)((s32)(v << 8) >> 8) * (1LL << (SPKPROT_FS_BITS - 23));
}

static inline void spkprot_process_s24(struct spkprot *p, s32 *dst, const s32 *src, u32 frames)
{
	s64 s[SPKPROT_CHANNELS];

	while (frames--) {
		s[0] = spkprot_load_s24(src++);
		s[1] = spkprot_load_s24(src++);
		spkprot_frame(p, s);
		*dst++ = (s32)(s[0] / (1LL << (SPKPROT_FS_BITS - 23)));
		*dst++ = (s32)(s[1] / (1LL << (SPKPROT_FS_BITS - 23)));
	}
}

/*
 * Known-answer test, run by the driver before it registers anything: 0.5 s of a full-scale 1 kHz
 * square must stay under the ceiling and must not be silent, and silence must become zero.
 * `p` is scratch memory and is left initialised.
 */
static inline bool spkprot_selftest(struct spkprot *p)
{
	const s64 fs = 1LL << SPKPROT_FS_BITS;
	s64 s[SPKPROT_CHANNELS], top = 0;
	bool ok = true;
	u32 i;

	spkprot_init(p);
	for (i = 0; i < SPKPROT_RATE / 2; i++) {
		s[0] = (i / 24) & 1 ? fs - 1 : -fs;
		s[1] = -s[0];
		spkprot_frame(p, s);
		if (spkprot_abs(s[0]) > SPKPROT_PEAK || spkprot_abs(s[1]) > SPKPROT_PEAK)
			ok = false;
		if (spkprot_abs(s[0]) > top)
			top = spkprot_abs(s[0]);
	}
	if (top < SPKPROT_PEAK / 2 || p->load[0] <= 0 || p->load[1] <= 0)
		ok = false;
	for (i = 0; i < SPKPROT_RATE / 2; i++) {
		s[0] = 0;
		s[1] = 0;
		spkprot_frame(p, s);
	}
	if (s[0] / (1LL << (SPKPROT_FS_BITS - 23)) || s[1] / (1LL << (SPKPROT_FS_BITS - 23)))
		ok = false;
	spkprot_init(p);
	return ok;
}

#endif
