# Speaker test plan, Nothing Phone (3a) Pro (A059P)

Nothing here has run on a phone yet. The stages go in order, each one only after the one before
passed. **Stage C makes sound and needs the owner's explicit approval for that one tone, given after
stage B2 passed. A general "go on" is not enough.**

## Before

- Phone booted into the RAM system with the ADSP running, battery 30–80 %, not on a charger, case off.
- The artifact `a059p-speakers` of one green CI build, copied to one directory on the phone.
- Do not load `3a-ovl-audio-i2c` or `snd-soc-tfa98xx`: that driver has its own settings and no limits.
  If either was loaded, reboot.
- `sudo ./stage.sh off` ends everything. If that hangs, hold the power button until the phone restarts.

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

Send the log. Revision 0b73 has been read on a Phone (3a) only, not on a Pro.

## Stage B: probe, amplifiers off

```
sudo ./stage.sh b
```

Loads the artifact's `snd-q6apm` (with the DSP shared memory unmap backports), the protected
`q6apm-dai`, the amplifier driver with `allow_start=0`, and the sound card. The driver releases each
reset for 10 ms, reads the revision, asserts reset again. Audio servers are stopped (SIGSTOP) so that
they do not open the new card.

- Pass: card `Nothing-Phone-3a-Pro`; both amplifiers `state reset`, `allow_start 0`; `adsp_gain_q13 2057`.
- **Stop** on any other state, any noise from the speakers, kernel warnings, or a warm phone.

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

## Stage C: one quiet tone — only with approval

Ask the owner: *"One 1 kHz tone, 1 second, left amplifier, −50 dBFS in the file and −62 dBFS at the
amplifier. May I play it?"* Only after a yes:

```
sudo ./stage.sh c left --user-approved-this-tone
```

This reloads the sound card. `snd-q6apm.ko` from the artifact makes the ADSP release the old buffer
mapping first, so the reload works.

Expected level: at most 12 mV peak at the coil if the amplifier turned full scale into 15 V (assumed
worst case), below 0.02 mW into 4 ohm. **It may well be inaudible; hold an ear at some distance in a
quiet room and never against the speaker.** Do not raise anything because it is quiet.

While it plays, the driver reads the status registers every 50 ms and asserts reset on:

- register 0x10: over temperature, over current, under voltage, device manager alarm, bit clock lost, TDM error
- register 0x13: over voltage
- die above 60 °C, supply above 5 V (the boost converter would be running), boost enable bit set
- someone else changing the power bits; an I2C error; the protected stream gone; 1500 ms on

Pass: `polls` ≥ 5, `fault 0`, `fault_bits 0000`, `max_vddp_mv` ≤ 5000, both back in `state reset`,
`max_out_ppm_fs` about 3160.

**Stop for good** (`./stage.sh off`, send the log, do not repeat) on any fault; on a tone that is loud,
distorted, crackles or does not end after a second; on a hum or click that is louder than the tone;
on smell or heat. After a fault the driver stays off until it is reloaded.

Then, with a new approval each: `c right`. Note which physical speaker plays for left and right.

## After stage C

Not part of this plan, and not to be done by editing a number and trying:

1. Measure the voltage at the speaker, or the sound level against the stock system, for the −50 dBFS
   tone. This gives the amplifier gain, which is unknown today.
2. Get the ratings of the Pro's two speakers (they differ from each other and from other phones').
3. Only then change `dsp/gen_limits.py`, in small steps, each step a commit with its own CI run.
4. Longer play than 1.5 s needs `max_on_ms=0` and stays below −36 dBFS RMS until step 2 is done.
