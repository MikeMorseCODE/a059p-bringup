# Speakers of the Nothing Phone (3a) Pro, with protection in the kernel

**State: tones on both speakers have played without a fault on a Pro**, and the owner heard the one on the left.
Both amplifiers measure temperature and supply. App sound is not set up. Overview:
[../README.md](../README.md), stages: [../TEST-PLAN.md](../TEST-PLAN.md).

## Why

The two TFA9873 amplifiers have no DSP. Stock Android protects the speakers in the ADSP with a vendor
library, sense data and calibration, none of which is used here. Without it, loud audio can destroy a speaker.

## Path

```
application -> ALSA buffer -> spkprot -> shadow buffer -> ADSP: fixed -6 dB -> I2S -> TFA9873 -> speaker
               vmalloc        kernel     the only memory                              boost off,
               no device                 the ADSP can read                            in reset when idle
               sees it
```

| Limit | Value | Where |
|---|---|---|
| Peak | −9.1 dBFS, hard clip after a limiter | `dsp/spkprot.h` |
| Sustained level per coil | −18 dBFS RMS, 3 s heating, 6 s cooling, survives reopening | `dsp/spkprot.h` |
| High-pass | 300 Hz, 24 dB/octave | `dsp/spkprot.h` |
| Fixed attenuation | −6 dB, acknowledged by the ADSP before a stream starts | `q6apm-dai` |
| At the amplifier | −15 dBFS peak, −24 dBFS RMS: 2.7 V peak, 0.15 W sustained at worst; as far as `spkprot.h` allows | sum of the above |
| Boost converter | never enabled, so the output cannot exceed the battery voltage | amplifier driver |
| Time | 1.5 s per stream by default (`max_on_ms`) | amplifier driver |

The numbers come from `dsp/gen_limits.py` and are compiled in. There is no control, module parameter or
sysfs file for them. The ratings of the Pro's speakers are unknown, and nothing is taken over
from the Phone (1). Known are the coils, 5.9 ohm (0x34) and 6.0 ohm (0x35), which the factory wrote into the
amplifiers (register 0xf5, R25C), and that the stock settings (`tfa98xx.cnt`) switch the boost converter on
for both. The estimate assumes 15 V at full scale. The coil temperature is not measured.

## Sound at every start

The system of a RAM boot lives in memory, so nothing on the phone can stay. `audio/tools/start-phone.py` does all of
it from the PC in one go (113 s): `fastboot boot`, `rootfs.sqfs`, this bundle to `/opt/a059p-audio`, `sound-on.sh`.
That script runs the silent stages A, B and B2 and then `app-audio.sh on`; if a stage fails, the sound stays off.
`app-audio.sh` writes the speakers and microphones into `/etc/pulse/default.pa.d`, so they survive a restart of PulseAudio.
A system installed to storage could run `sound-on.sh` from OpenRC; nothing here installs one.

## Why an application cannot get around it

- `q6apm-dai` copies every period through `spkprot` before it tells the ADSP about it. This is also so for
  mmap: the application maps the ALSA buffer, which no device has mapped.
- Playback is one stream, 48 kHz, stereo. Compressed offload, push/pull and pause are removed.
- The topology has no volume control. The driver refuses one that has: the stock topology offers up to +18 dB.
- The amplifier driver needs a symbol that only this `q6apm-dai` exports, so it does not load next to the stock
  one. It powers up only for a stream that runs through the protection, and stays off unless root sets its
  `allow_start` parameter. Setting it back ends the output within 50 ms.
- If the player crashes, ALSA stops the stream and the amplifier goes into reset.
- A volume slider changes samples before the protection. It can only make them quieter than the ceiling.

## What can still get around it

1. **Root.** It can open `allow_start`; the protection still applies then. It can also load the stock `q6apm-dai` with the vendor amplifier driver. Both ship in the release
   (`3a-ovl-audio-i2c.ko`, `snd-soc-tfa98xx.ko`). It can also write to the amplifiers through `/dev/i2c-*` or
   replace modules and topology. To close this: remove those files, turn off `CONFIG_I2C_CHARDEV`, enforce
   module signatures. That is a decision about the whole image and is not done here.
2. **The ADSP.** It is a black box after the shadow buffer. The attenuation is acknowledged, not read back,
   and a fault in the ADSP could send anything. The amplifier would play it, limited by the battery voltage only.
3. **The model.** There is no measurement of coil temperature or excursion, only an estimate from the signal.
4. **Unknown numbers:** amplifier gain and speaker ratings, see above.

## Files

| | |
|---|---|
| `dsp/`, `tests/` | protection maths in integers, one header for kernel and tests |
| `kernel/patches/0001`–`0007` | upstream commits (`milos-7.2.y-wip-audio-speaker-only`) and the reverts they need |
| `kernel/patches/0008`, `0009` | card entry for the Pro; protection in `q6apm-dai` |
| `kernel/patches/0010`–`0012` | upstream: release the ADSP's memory with the card; for the boot image's `snd-q6apm.ko` |
| `kernel/modules/` | amplifier driver, overlay loader |
| `dts/`, `topology/` | two overlays (bus only; the card with amplifiers and microphones) and the topology of the card |
| `tools/`, `ci/` | test stages, test signals, module checks |

The release's `snd-q6apm.ko` is not the plain build: the reference port added vendor module loading to it
(its patch 0003). That patch appends one field to `struct q6apm`, which nothing here looks into, so the
shared structures should match. CI checks symbol names, not structure layouts.

Modules go with exactly `7.2.0-gae506b2c9129-dirty`. The patches change the source but not the release
string, which is why CI uses `git apply` and never commits.

### Upstream or the reference port

The card and clock code is upstream's: the bit clock is on only while a stream is open, and the graph
starts at prepare. The reference port (`qcom,milos-sndcard`) keeps the clock on all the time.

Not taken, with reasons:

- `822f34b650`: this kernel installs the APR callback after probe, so the race it fixes cannot occur.
- `394e1d6c5e`, `f278b3c5c6` (payload sizes): they are in `snd-q6apm.ko`, which stays stock here. Replacing it
  means unloading the clock provider too. Take them if stage B2 shows that the ADSP rejects the media format.
- AW88261 and Fairphone 6 device tree: other amplifiers.
- The upstream TFA9873 driver (pending, v3) and the vendor driver: see [../README.md](../README.md).

## Shared with the microphones

`q6apm-dai`, `q6apm-lpass-dais` and `snd-soc-sc8280xp` serve both halves of the card. Capture in
`q6apm-dai` keeps its own path, without the limiter. Patch 0007 changes when capture graphs start as well.

## Guesses, to be confirmed on the phone

- reset lines active high (vendor default; GPIO numbers are from the Pro's own stock tree)
- register settings: revision settings of the vendor driver plus the "receiver" profile of the Phone (1)
- that the amplifier locks to the bit clock without the clock table that the vendor driver writes
- which physical speaker is 0x34 and which 0x35
- that the ADSP's VOL_CTRL treats 0x2000 as unity, as the stock topology implies
- the over-current thresholds of the chip are the power-on defaults

## Sources and licences

- `kernel/patches`: Linux, GPL-2.0-only, authors in each patch.
- amplifier driver: written here, GPL-2.0-only. Register sequence from the NXP/Goodix `tfa98xx` driver as published
  by Nothing (GPL-2.0) and from github.com/frost-1256/spacewar-audio (MIT).
- `dts/`: based on github.com/qu33rl1nk/pmos-nothing-phone-3a (BSD-3-Clause).
- `topology/`: based on github.com/linux-msm/audioreach-topology (BSD-3-Clause, Linaro).
- No firmware, calibration data or vendor container is included, and none is used.
