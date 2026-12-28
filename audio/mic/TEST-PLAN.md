# Microphone test plan (A059P)

**Steps 0 and 1 have run once**, with a detection bug that is fixed now ([log](evidence/detect-1.txt)). Both codec devices attached. Steps 2 to 5 have not been run; their expected output comes from the source.

- Stop at the first step that fails, and save the log.
- No step plays sound. Do not load the speaker overlay or `snd-soc-tfa98xx` in the same boot.
- Everything lives in RAM. A reboot undoes it.
- Commands run as root on the phone.

## 0. Prepare

Get both CI artifacts, `a059p-mic-modules` and `a059p-mic-overlay-topology`. Put all files in `/root/mic`. Do not put the modules in `/lib/modules`, or they may load by themselves without `detect_only`.

```sh
cd /root/mic
uname -r                                  # 7.2.0-gae506b2c9129-dirty
cat /proc/asound/cards                    # no Nothing-Phone-3a card
cat /sys/class/remoteproc/*/name /sys/class/remoteproc/*/state   # adsp running
mkdir -p /lib/firmware/qcom/milos
cp a059p-mic-codec.dtbo a059p-mic.dtbo /lib/firmware/
cp Nothing-Phone-3a-Mic-tplg.bin /lib/firmware/qcom/milos/
chmod +x mic-dsp.sh && ./mic-dsp.sh
ls /sys/bus/platform/drivers/tx_macro /sys/bus/platform/drivers/rx_macro   # one device in each
```

`mic-dsp.sh` loads the artifact's `snd-q6apm.ko` before `q6prm`, then `pinctrl-milos-lpass-lpi`, `q6prm`, `q6prm-clocks`, `q6apm-dai` and `q6apm-lpass-dais`. Do not `modprobe snd-q6apm`: that loads the stock module from the rootfs. The stock module does not release the DSP buffer mapping when the card is removed, so a second card load fails (`0x0100100d` timeout, `0x0100100c` error 1). The artifact's module has the unmap backports and makes card reloads work.

Stop if the ADSP is not running or a macro has no device. The macros supply the bus clock.

## 1. Detect the chip

No sound card, no capture. This powers the codec rails, pulses its reset and starts both SoundWire buses. The SoundWire core sets up its standard bus registers. The driver itself writes only the two page selectors.

**1a. After a fresh boot:**

```sh
echo MICDET2 > /dev/kmsg
insmod snd-soc-wcd-common.ko
insmod snd-soc-wcd9378.ko detect_only=1
insmod a059p-ovl-mic-codec.ko
sleep 14
dmesg | sed -n '/MICDET2/,$p' | tee 1-detect.log
grep . /sys/bus/soundwire/devices/sdw:*/status
```

**1b. Overlay already applied by an earlier detection, no reboot.** Replace only `snd-soc-wcd9378.ko`. Leave `snd-soc-wcd-common` and the overlay loader alone.

```sh
cat /sys/module/snd_soc_wcd9378/parameters/detect_only   # must be Y
cat /sys/module/snd_soc_wcd9378/refcnt                   # must be 0
cat /proc/asound/cards                                   # must list no Nothing-Phone-3a card
echo MICDET2 > /dev/kmsg
rmmod snd_soc_wcd9378 && insmod ./snd-soc-wcd9378.ko detect_only=1
sleep 14
dmesg | sed -n '/MICDET2/,$p' | tee 1-detect.log
grep . /sys/bus/soundwire/devices/sdw:*/status
```

If one of the three checks fails, reboot and use 1a. Never swap the module while a sound card uses it. From the source the swap is safe in this state, but it has not been tried.

With 1b these are expected and harmless: `left the bus in reset`, `runtime PM trying to activate child device ... parent ... is not active` for the RX device, and SoundWire errors from `3210000`. The RX result does not count after a swap. Reboot before step 2 in any case.

Expected order in the log:

1. `detect: reset asserted`, `detect: reset released`
2. `detect: TX device attached`, `detect: TX init complete`
3. ten ID lines and four lines with a reset default
4. `detect: 4 of 4 reset defaults match`

After a fresh boot RX also prints `attached` and `init complete`.

Read the log like this:

- **4 of 4**: register access works on the released Image. Go on to step 2 after a reboot.
- **0 of 4, or `read failed`**: paging does not work. Stop. Do not go on to capture.
- **1 to 3 of 4**: paging works at least partly. Stop and send the log.
- **`init NOT complete`**: printed about 12 s after loading if a device never attached. Check `grep gpio162 /sys/kernel/debug/gpio` (should be high) and the `vreg_l7b`, `vreg_l8b`, `vreg_bob` lines of `/sys/kernel/debug/regulator/regulator_summary`. A device that attaches later is still checked.
- **`still attached after 200 ms in reset`** (1b only): the result is not reliable. Reboot and use 1a.
- **`initialization failed`**: the SoundWire core could not set the device up. Send the log.

The `din-ports` and `dout-ports` mismatch lines of `3210000` are harmless. No such line for `33b0000` is correct: that controller has four ports and stock uses three. See the README.

## 2. Card, no capture yet

**Reboot first.** The two overlays cannot be stacked. Repeat step 0, then:

```sh
dmesg -C
modprobe snd-soc-sc8280xp
insmod snd-soc-wcd-common.ko
insmod snd-soc-wcd9378.ko
insmod a059p-ovl-mic.ko
sleep 10
dmesg | tee /root/mic/2-card.log
cat /proc/asound/cards /proc/asound/pcm
amixer -c 0 controls > /root/mic/2-controls.txt
```

Pass: card `Nothing-Phone-3a-Mic`, one `capture` device and no `playback` device. If a playback device is listed, stop.

This step writes the codec's start-up registers, including the headphone sequencer timings. No output is switched on.

## 3. First capture

Needs `alsa-utils`. ADC1 with AMIC1 comes first because it uses the first data lane.

```sh
chmod +x mic-rec.sh
./mic-rec.sh 1 1
```

Speak during the recording. The script prints peak, rms and dc. Then record the other pairs:

```sh
for p in "1 2" "2 2" "2 3" "3 1" "3 4"; do ./mic-rec.sh $p; done
dmesg | tee /root/mic/3-capture.log
```

- **Peak 0**: no data on the bus, or the wrong `SWR_MIC` input.
- **A few counts of steady noise**: the ADC works, but probably no microphone sits on that AMIC.
- **`sequencer not in PS0`**: the codec refused to power that ADC. Save the log.
- **`arecord` input/output error**: the DSP graph did not start. Look for `q6apm` in the log.

Copy the WAV files to the PC to listen. Do not play them on the phone.

## 4. Find the microphones

For each pair with a live signal, record again while tapping lightly next to each microphone opening. The pair with the largest peak belongs to that opening. Qualcomm designs usually use AMIC2 for a headset, so it may be empty here (a guess).

That result decides the UCM profile.

## 5. Source-built kernel (optional)

Only needed to run the driver as upstream intends. Build the base commit plus `probe/nura-frogger-milos-7.2.patch` plus `audio/mic/patches/kernel/*.patch`.

- The version string must stay `7.2.0-gae506b2c9129-dirty`, or the modules must be rebuilt.
- Run steps 1 to 3 as above. Then repeat step 1 with `core_paging=1 detect_only=1`. The same registers should read the same values.
- Never use `core_paging=1` on the released Image.

## Report back

`1-detect.log`, `2-card.log`, `2-controls.txt`, `3-capture.log` and the printed levels. Check the logs for serial numbers, phone numbers and Wi-Fi names before sharing. Do not commit recordings.
