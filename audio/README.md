# Audio of the Nothing Phone (3a) Pro (A059P)

One sound card, `Nothing-Phone-3a-Pro`: two TFA9873 speaker amplifiers with protection in the kernel, and
the built-in microphones on the WCD9378 codec. The ADSP takes one card per boot, so both halves share one
overlay, one topology and one set of modules.

**State:** built and checked in CI (`.github/workflows/audio-build.yml`, artifact `a059p-audio`). Its two
halves have each been seen on a phone, the combined card has not. No tone has been played and nothing has
been recorded. Next: [TEST-PLAN.md](TEST-PLAN.md).

| | |
|---|---|
| [speakers/](speakers/README.md) | protection, amplifier driver, machine and DSP driver patches, **the card**: overlay, topology, `stage.sh` |
| [mic/](mic/README.md) | codec driver and SoundWire patches, codec nodes, capture half of the topology, `mic-rec.sh` |
| `tests/test_tools.py` | runs both phone scripts against a fake `/sys` and `/proc` |

Rules that are easy to break:

- **One `&{/}` block in the overlay.** Two blocks that both add to `/sound` compile and pass `fdtoverlay`, but
  the kernel refuses them. The capture-only overlay of the former `audio/mic` branch had this fault.
  `speakers/ci/check_overlay.sh` checks for it.
- **Do not reload the card.** Unloading leaves its shared memory mapped in the ADSP and the next card fails.
  This is why `allow_start` can be changed at runtime. The upstream fix is `speakers/kernel/patches/0010` to
  `0012`, in `snd-q6apm.ko`. That module has to come with the boot image: on a running phone the bound audio
  macros hold clocks of `q6prm_clocks`, which holds `snd-q6apm`, so `rmmod` is refused. CI builds it as
  `a059p-boot-image-module`. It does not have the reference port's vendor module loading, which this card
  does not use. Not tested on a phone.
- **`allow_start` reads as `Y` or `N`** in `/sys/module`, and as 1 or 0 in the driver's `status` file.

## Collected upstream patches

Verdict on each patch in `docs/upstream/incoming/audio/` (branch `swarm/upstream-fetch`) for this card, from
reading the patches. Where this differs from the NOTES there, the reason is given.

Carried here:

- WCD9378 non-SDCA mode v3 (2026-11-27): `mic/patches/codec/0002`. v1 and v2 are older versions of it.
- MI2S clock control, board-specific sc8280xp config, Milos card, graph start at prepare:
  `speakers/kernel/patches/0003`, `0004`, `0006`, `0007`.
- Vendor CAPI/AMDB modules: already in the released `snd-q6apm.ko`, which stays as it is.

Not carried:

- **TFA9873 codec driver v3** (NOTES: apply). It has no speaker protection, and it takes boost and gain settings
  from the vendor's container file. Our driver never enables the boost converter and runs only behind the
  limiter. It also needs the TFA9865 driver, which 7.2 does not have. One detail was taken from it: the chip
  ignores I2C writes for some milliseconds after a soft reset, so our driver now waits 5 ms instead of 1.
- **WCD9378 deferred SCP init v2** (NOTES: apply). It changes `wcd9378-sdca.c` only. The phone's codec is the
  other fusing, and our backport does not contain that file.
- **SDCA cascade for class_id 0** (NOTES: apply). It acts only if `sdca_data.num_functions` is set, which the
  non-SDCA mode never does. It is also in the built-in SoundWire core. Only jack detection needs it.
- **q6apm callback after drvdata v7, SPF ready wait v12** (NOTES: apply). Both change `snd-q6apm.ko`. Replacing it
  also means unloading the clock provider, and this 7.2 kernel does not have the race. For a source-built
  kernel they are worth another look.
- Speaker protection v3 to v6 (`audioreach-sp`): senses voltage and current in WSA amplifiers, not in a TFA9873.
- SDCA jack detection: the phone has no headphone jack.
- Binding documents: nothing here is built from them.
