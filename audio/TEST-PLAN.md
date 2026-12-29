# Audio test plan, Nothing Phone (3a) Pro (A059P)

Seen on a Pro on 2026-12-28, with the card for speakers and microphones: A, B and B2 pass. C first ended with a
TDM error on 0x35, because its second sink sat on the slot of its first one after a reset; with every slot set, C
left and C right play without a fault, and the output stage of the played side engages. Nobody has heard the
tone. **Both chips showed no temperature and 0 mV**, so the 60 C and 5 V limits of the driver did nothing; only the
fault flags of the chip did. The driver now enables the sense data like the stock settings. Until stage C shows
real values, stage.sh does not let it pass. That did not help: the chip reports low-power mode 1 at this level
(register 0x6e), and the vendor driver does not read the battery voltage in that mode either. Stage D is the same tone
16 dB louder, still inside the limits of the protection (worst case 75 mV peak, 0.7 mW into 4 ohm), with an
approval of its own. **D left was played once without a fault, and the owner heard it, quietly**: the first sound. The
sensors stayed silent there too, still in low-power mode 1. `lpm1_sweep=Y` then tried all four settings of that
mode in one tone: with 1 and 2 both chips measure (36 to 37 C, 3.8 V, like the fuel gauge), with 0 and 3 they do not. The
driver now uses 1 and ends the output after 200 ms without a measurement. After that both sides of D
passed with readings. The limits then went up by 12 dB at the amplifier, to the most that `spkprot.h` allows; the files of C
and D became 6 dB softer, so that they play as before. Stage E is a 5 s melody inside the new limits (worst case about 15 mW
sustained into 4 ohm). **E and then Firefox through `app-audio.sh` played cleanly on both sides, too quietly.** The
limits therefore went up by another 12 dB (worst case 0.15 W into the 5.9 ohm that the factory measured); C, D and E play as
before, only application sound gets louder. That was clean too, and the peak limit alone then went up by 3 dB more
(2.7 V peak, the sustained limit unchanged). **B3 passed**: AMIC1 and AMIC3 are the microphones of the
phone, see `mic/README.md`. The stages go in order, each one
only after the one before passed.
**Stage C makes sound and needs the owner's explicit approval for that one tone, given after
stage B2 passed. A general "go on" is not enough.**

## Before

- Phone booted into the RAM system with the ADSP running, battery 30–80 %, not on a charger, case off.
- The artifact `a059p-audio` of one green CI build, copied to one directory on the phone.
- Do not load `3a-ovl-audio-i2c` or `snd-soc-tfa98xx`: that driver has its own settings and no limits.
  Nor an overlay of the former branches `audio/speakers` and `audio/mic`: the ADSP takes one card. If any
  of these was loaded, reboot.
- **One card per boot.** `sudo ./stage.sh off` ends everything, and the next stage B needs a reboot: the
  ADSP does not release the memory of the first card. If `off` hangs, hold the power button until the
  phone restarts.

`stage.sh` stops by itself at each condition below and writes `/tmp/a059p-speakers.log`.

## Stage A: read the chip revision

```
sudo ./stage.sh a
```

Applies `a059p-amp-bus.dtbo` (the I2C bus and nothing on it) and reads registers 0x03 and 0x00 of
0x34 and 0x35 with `i2ctransfer`. No register is written, no reset line is touched, no driver binds.

- Pass: register 0x03 reads `0x0b 0x73` on both. In register 0x00 bit 0 (powered down) should be 1.
- No answer on both: the chips may be held in reset. Not a failure; stage B releases the reset for 10 ms.
- **Stop** if the revision is different (the driver would refuse it as well), if only one answers, or
  if bit 0 of register 0x00 is 0: someone has already switched the amplifier on.

Seen on a Pro: `0b73` and `4201` on both.

## Stage B: probe, amplifiers off

```
sudo ./stage.sh b
```

Loads the codec driver, applies `a059p-card.dtbo`, then loads the protected `q6apm-dai`, the amplifier
driver with `allow_start=0`, and the sound card. The amplifier driver releases each reset for 10 ms, reads
the revision, asserts reset again. The codec is powered and reset, and its start-up registers are written;
no output of it is switched on. Audio servers are stopped (SIGSTOP) so that they do not open the new card.

- Pass: card `Nothing-Phone-3a-Pro` with one playback and one capture device; both amplifiers
  `state reset`, `allow_start 0`, `fault 0`; `adsp_gain_q13 4095`; both codec devices `Attached`.
- **Stop** on any other state, any noise from the speakers, kernel warnings, or a warm phone.
- Harmless: `din-ports` and `dout-ports` mismatch lines of `3210000.soundwire`.
- `no sound card`: usually the codec did not attach. Check `grep gpio162 /sys/kernel/debug/gpio` (should
  be high) and `vreg_l7b`, `vreg_l8b`, `vreg_bob` in `/sys/kernel/debug/regulator/regulator_summary`.

## Stage B2: silence into the ADSP, amplifiers still in reset

```
sudo ./stage.sh b2
```

One second of digital zero through protection, ADSP and I2S. The amplifiers do not leave reset, so
this tests clocks, topology and the fixed attenuation without any risk to the speakers.

- Pass: `aplay` ends without error, `frames` grew by at least 48000, `max_out_ppm_fs` did not change,
  both amplifiers `state reset`, `polls 0`.
- **Stop** if the kernel log says `ADSP refused the fixed attenuation` or `topology without the fixed
  attenuation`, or has `gprsvc`/`APM` errors. Do not work around it: that is the second safety stage.

## Stage B3: microphones, amplifiers still in reset

```
sudo ./mic-rec.sh 1 1
```

Speak during the 5 seconds. The script prints peak, rms and dc and deletes the recording; add a file name
to keep it, for listening on the PC. It starts only if both amplifiers are in reset without a fault,
`allow_start` is off and nothing plays, and it checks that again at the end. ADC1 with AMIC1 comes first
because it uses the first data lane. Then the other pairs:

```
for p in "1 2" "2 2" "2 3" "3 1" "3 4"; do sudo ./mic-rec.sh $p; done
```

- Pass: at least one pair whose level follows the voice. On a Pro these are 1 1, 3 1 and 2 3.
- Peak 0: no data on the bus, or the wrong `SWR_MIC` input. Do not raise the gain.
- A few counts of steady noise: the ADC works, but probably no microphone sits on that AMIC.
- `sequencer not in PS0` in the kernel log: the codec refused to power that ADC. Save the log.
- `arecord` input/output error: the DSP graph did not start. Look for `q6apm` in the log.
- **Stop** if the script says that an amplifier or the gate changed.

To find the microphones, record each live pair again while tapping lightly next to each opening. The
largest peak belongs to that opening. Send the levels and `dmesg`; do not commit recordings.

Stage C does not depend on B3.

## Stage C: one quiet tone — only with approval

Ask the owner: *"One 1 kHz tone, 1 second, left amplifier, −56 dBFS in the file and −62 dBFS at the
amplifier. May I play it?"* Only after a yes:

```
sudo ./stage.sh c left --user-approved-this-tone
```

Expected level: at most 12 mV peak at the coil if the amplifier turned full scale into 15 V (assumed
worst case), below 0.02 mW into 4 ohm. **It may well be inaudible; hold an ear at some distance in a
quiet room and never against the speaker.** Do not raise anything because it is quiet.

The card and `q6apm-dai` stay loaded from stage B2. The script sets the driver's `allow_start` parameter for
this one tone and clears it on every way out, signals included. Clearing it also makes the driver assert
reset within 50 ms. The first attempt reloaded the card instead, and the ADSP refused it.

While it plays, the driver reads the status registers every 50 ms and asserts reset on:

- register 0x10: over temperature, over current, under voltage, device manager alarm, bit clock lost, TDM error
- register 0x13: over voltage
- die above 60 °C, supply above 5 V (the boost converter would be running), boost enable bit set
- someone else changing the power bits; an I2C error; the protected stream gone; `allow_start` cleared;
  1500 ms on

Pass: `polls` ≥ 5, `fault 0`, `fault_bits 0000`, `max_vddp_mv` ≤ 5000, both back in `state reset`,
`max_out_ppm_fs` about 1560.

**Stop for good** (`./stage.sh off`, send the log, do not repeat) on any fault; on a tone that is loud,
distorted, crackles or does not end after a second; on a hum or click that is louder than the tone;
on smell or heat. After a fault the driver stays off until the next boot.

Then, with a new approval each: `c right`. Note which physical speaker plays for left and right.

## Source-built kernel (optional)

Only to run the codec driver as upstream intends: base commit, `probe/nura-frogger-milos-7.2.patch` and
`audio/mic/patches/soundwire/*.patch`. Keep the version string `7.2.0-gae506b2c9129-dirty` or rebuild the
modules. Then `core_paging=1` for `snd-soc-wcd9378` hands register paging to the kernel. **Never use it on
the released Image**: writes would go to the wrong registers.

## After stage C

Not part of this plan, and not to be done by editing a number and trying:

1. Measure the voltage at the speaker, or the sound level against the stock system, for the −56 dBFS
   tone. This gives the amplifier gain, which is unknown today.
2. Get the ratings of the Pro's two speakers (they differ from each other and from other phones').
3. Only then change `dsp/gen_limits.py`, in small steps, each step a commit with its own CI run.
4. Longer play than 1.5 s needs `max_on_ms=0` and stays below −18 dBFS RMS until step 2 is done.
