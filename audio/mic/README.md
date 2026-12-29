# Built-in microphones (WCD9378) on the A059P

**On the phone the codec attaches on both buses and 4 of 4 register defaults match (CI run 52285904473), so register access works on the released Image. Nothing has been recorded.** The first run is in [evidence/detect-1.txt](evidence/detect-1.txt). Overview: [../README.md](../README.md), steps: [../TEST-PLAN.md](../TEST-PLAN.md) stage B3.

## What is here

- `patches/codec/`: applied to the 7.2 base to build `snd-soc-wcd-common.ko` and `snd-soc-wcd9378.ko`.
  - `0001`: upstream `eedf01508d86`. Bounds the interrupt loop.
  - `0002`: backport of "ASoC: codecs: wcd9378: add non-SDCA (mobile) mode support" v3 by Jorijn van der Graaf and Ravi Hothi. Pending upstream, not merged. `wcd9378.c` and `wcd9378.h` are identical to v3. Mobile path only, because 7.2's SDCA class driver cannot carry the merged `wcd9378-sdca.c`.
  - `0003`: ours. Lets the driver run on the released Image, and adds `detect_only`.
- `patches/soundwire/`: SoundWire controller fixes for a source-built Image. That driver is built in, so they cannot ship as modules. CI compiles `drivers/soundwire/` with them, not a full Image.
- `dts/a059p-mic-codec.dtsi`: the codec. The card is in `../speakers/dts/a059p-card.dtso`, which includes it.
- `topology/a059p-capture.m4`: the capture half of the card's topology.
- `tools/mic-rec.sh`: records 5 s from one microphone path, only while the amplifiers are held in reset.

The driver keeps the series' headphone code. The card has no link to it, so nothing can start it.

## SoundWire fixes missing from 7.2

- `999f80904763` (v7.3): SCP address paging. Without it every codec register access lands in page 0.
- `f64c5d5ff8f9` (v7.3): sets the bus `mclk_freq`. Without it initialisation of both codec devices fails.
- `eb9ea1a0fa28` (v7.4): caches the page registers. Only multi-byte writes need it, that is the headphone volume. Capture does not.
- `6c067677192f` (v7.4): interrupt race on bus suspend. Not required by the series; included because it can break re-enumeration.

The series as posted therefore does not work on the released Image. Patch `0003` does the first two from the module instead: it writes the page registers itself and fills in `mclk_freq`. Paging works on the phone. That it is enough for capture comes from the source and is untested.

On a kernel with `patches/soundwire`, the same driver works unchanged. `core_paging=1` hands paging to the core. **Never set it on the released Image**: writes would go to the wrong registers.

## Checked against the phone's own device tree

- Reset gpio162, L7B and L8B at 1.8 V, BOB, mic bias 2.75 / 2.70 / 2.75 V, bus addresses, interrupts and bus pins.
- TX pin drive strength: stock 2 mA, `milos.dtsi` 4 mA. The overlay uses 2.
- Port 3 sample interval: `milos.dtsi` 3, stock works out to 1. The overlay uses 1.
- ADC1, 2 and 3 go to master ports 1, 2 and 3. The series' binding example uses `<2 2 2 3 4>`; stock numbers its ports differently.

## Three or four TX ports

The controller has four input ports, and stock uses the first three. Both are true, and the port map stays.

- **Hardware: 4.** `qcom.c` logs a mismatch whenever `qcom,din-ports` differs from `SWRM_COMP_PARAMS`. `milos.dtsi` says 4 and nothing was logged.
- **Stock: 3.** `va_swr_master` has `qcom,swr-num-ports = <3>` and maps ports 1 to 3, four channels each. That is 12 channels, and the TX macro has exactly 12 inputs (`TX SWR_INPUT0` to `11`).
- **The RX bus shows the same gap.** The phone reports 6 + 1 ports there and stock uses 6. The vendor driver never compares its count with the hardware.
- **Port numbers mean the same in both drivers.** Vendor and mainline use the same register, `0x1124 + 0x100 * (port - 1)`.
- **Each ADC arrives on channel 1 of its port**, because 7.2's `qcom.c` copies the codec's channel mask. That gives inputs 0, 4 and 8.

What port 4 is wired to is unknown. Only a recording proves the map.

## Why the first detection timed out

A bug in `detect_only`, fixed since. It waited for the TX device inside the driver's probe, which runs before `qcom_swrm_probe()` starts the bus. Normal mode waits when the card binds, and the card needs the DAI of `swr2`, which is registered after that bus has started. Keep `<&swr2 0>` in the capture link for this reason.

## Seen on a Pro (stage B3)

- **AMIC1** (ADC1 or ADC3) and **AMIC3** (ADC2) are live, the pair of the stock `speaker-mic`. AMIC2 (the headset in the stock
  file) gives only noise, AMIC4 almost only noise. A 1 kHz tone is five times stronger in AMIC1 from the right amplifier
  (0x35) than from the left, and nearly three times stronger in AMIC3 from the left one (0x34).
- `q6apm-dai` captures two channels or more, so both decimators run.
- Playback and capture run together, through PulseAudio as well (`app-audio.sh`: left AMIC1, right AMIC3). No voice test yet.

## Guesses

- Compatible `sdw20217011000` with `reg` 3 and 4: from the binding, not read from this phone.
- `TX SWR_INPUT` 0, 4 and 8 for ADC1, 2 and 3: derived from the stock channel order.

## Not done

- **No UCM profile.** `app-audio.sh` sets the controls instead.
- No Fairphone 6 microphone files were adapted. The milos-mainline kernel and UCM branches checked have speakers only.
