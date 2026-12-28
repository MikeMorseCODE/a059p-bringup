# Built-in microphones (WCD9378) on the A059P

**Detection has run on a phone once: the codec answers on both buses ([log](evidence/detect-1.txt)). Register access and capture are not proven.** Steps for the phone: [TEST-PLAN.md](TEST-PLAN.md).

## What is here

- `patches/codec/`: applied to the 7.2 base to build `snd-soc-wcd-common.ko` and `snd-soc-wcd9378.ko`.
  - `0001`: upstream `eedf01508d86`. Bounds the interrupt loop.
  - `0002`: backport of "ASoC: codecs: wcd9378: add non-SDCA (mobile) mode support" v3 by Jorijn van der Graaf and Ravi Hothi. Pending upstream, not merged. Mobile path only, because 7.2's SDCA class driver cannot carry the merged `wcd9378-sdca.c`.
  - `0003`: ours. Lets the driver run on the released Image, and adds `detect_only`.
- `patches/kernel/`: SoundWire controller fixes for a source-built Image. That driver is built in, so they cannot ship as modules. CI compiles `drivers/soundwire/` with them, not a full Image.
- `patches/q6apm/`: three upstream backports for `snd-q6apm.ko` (shared with the speakers branch). Without them the ADSP keeps the old shared memory mapping when the sound card is removed, so the next card load fails to map its buffer again (`0x0100100d` timeout, `0x0100100c` error 1). CI builds `snd-q6apm.ko` from the same tree with these patches and puts it into `a059p-mic-modules`.
- `dts/`: `a059p-mic-codec.dtso` (codec, no card), `a059p-mic.dtso` (codec plus capture-only card).
- `topology/`: capture-only AudioReach topology.
- `ovl/`: modules that apply the overlays.
- `tools/mic-rec.sh`: sets one microphone path and records 5 s.
- `tools/mic-dsp.sh`: loads the artifact's `snd-q6apm.ko` before `q6prm`, then the other DSP modules. `modprobe` would otherwise pull the stock `snd-q6apm` from the rootfs.

The driver keeps the series' headphone code. The card has no playback link, so nothing can start it.

## SoundWire fixes missing from 7.2

- `999f80904763` (v7.3): SCP address paging. Without it every codec register access lands in page 0.
- `f64c5d5ff8f9` (v7.3): sets the bus `mclk_freq`. Without it initialisation of both codec devices fails.
- `eb9ea1a0fa28` (v7.4): caches the page registers. Only multi-byte writes need it, that is the headphone volume. Capture does not.
- `6c067677192f` (v7.4): interrupt race on bus suspend. Not required by the series; included because it can break re-enumeration.

The series as posted therefore does not work on the released Image. Patch `0003` does the first two from the module instead: it writes the page registers itself and fills in `mclk_freq`. From reading the source this is enough for capture. It is untested.

On a kernel with `patches/kernel`, the same driver works unchanged. `core_paging=1` hands paging to the core. **Never set it on the released Image**: writes would go to the wrong registers.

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

A bug in `detect_only`, not in the codec. It waited for the TX device inside the driver's probe. `qcom_swrm_probe()` adds the devices, which runs that probe, and only then calls `qcom_swrm_init()`, which starts the bus. The device could not attach until the wait gave up. RX passed because its bus was already running.

Normal mode does not wait there. The codec waits when the card binds, and the card needs the DAI of `swr2`, which is registered after that bus has started. Keep `<&swr2 0>` in the capture link for this reason.

## Guesses

- **Which AMICs are fitted.** The stock routing table is Qualcomm's reference one.
- Compatible `sdw20217011000` with `reg` 3 and 4: from the binding, not read from this phone.
- `TX SWR_INPUT` 0, 4 and 8 for ADC1, 2 and 3: derived from the stock channel order.

## Not done

- **No UCM profile.** It needs the result of step 4 of the test plan.
- No Fairphone 6 microphone files were adapted. The milos-mainline kernel and UCM branches checked have speakers only.

## Merging with the speaker card

Include `a059p-mic-codec.dtsi` and `a059p-mic-capture-link.dtsi` in the speaker overlay. The card then uses its own model name and topology. Nura's topology already has `MultiMedia3` and `TX_CODEC_DMA_TX_3` with the same IDs. Only one card can use the DSP, so do not load both overlays.

The two branches share `snd-q6apm.ko`, `q6apm-dai` and `snd-soc-sc8280xp`. Both builds make `snd-q6apm.ko` from the same three `q6apm` backports; use the modules from one build.
