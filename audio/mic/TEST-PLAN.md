# Microphone test plan (A059P)

**Nothing below has been run on hardware.** Expected output comes from the source.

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
for m in pinctrl-milos-lpass-lpi q6prm q6prm-clocks snd-q6apm q6apm-dai q6apm-lpass-dais; do modprobe $m || echo "missing $m"; done
ls /sys/bus/platform/drivers/tx_macro /sys/bus/platform/drivers/rx_macro   # one device in each
```

Stop if the ADSP is not running or a macro has no device. The macros supply the bus clock.

## 1. Detect the chip (first hardware test)

No sound card, no capture. This powers the codec rails, pulses its reset and starts both SoundWire buses. The SoundWire core sets up its standard bus registers. Apart from the page selectors, the driver writes nothing to the codec.

```sh
dmesg -C
insmod snd-soc-wcd-common.ko
insmod snd-soc-wcd9378.ko detect_only=1
insmod a059p-ovl-mic-codec.ko
sleep 8
dmesg | tee /root/mic/1-detect.log
grep . /sys/bus/soundwire/devices/sdw:*/status /sys/bus/soundwire/devices/sdw:*/device_number
```

Pass:

- `detect: RX device enumerated (0)` and `detect: TX device enumerated (0)`
- `detect: 4 of 4 reset defaults match`
- both devices `Attached`

Keep the ID lines. Manufacturer `0x17 0x02` and part `0x10 0x01` are likely, not confirmed.

Read the log like this:

- **`din-ports (4) mismatch with controller (3)`**: expected. It confirms the stock layout of three TX ports, which the port map relies on. If the line is missing, the controller has four ports and `qcom,port-mapping` in the overlay needs another look before step 3.
- **Enumerated, but 0 of 4 match**: paging is not working. Stop. Do not go on to capture.
- **TX or RX did not enumerate**: check `grep gpio162 /sys/kernel/debug/gpio` (should be high) and the `vreg_l7b`, `vreg_l8b`, `vreg_bob` lines of `/sys/kernel/debug/regulator/regulator_summary`.
- **No `detect:` line at all**: a bus did not start. Look for `qcom-soundwire`, and `cat /sys/kernel/debug/devices_deferred`.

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
