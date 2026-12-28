# Upstream work for SM7635 / Milos (checked 2026-12-28)

Sources: torvalds/linux (latest tag v7.4; v7.5 merge window), milos-mainline/linux,
patchwork.kernel.org (linux-arm-msm). lore.kernel.org blocked automated search.
Our base, ae506b2c9129, is the current tip of milos-7.2.y.

## Merged in mainline, not in v7.4 (expected in v7.5)
- milos-nothing-asteroids: UFS a44dec637b, panel d72c2b5d2e, Wi-Fi f7ddb90396,
  Bluetooth 780a9233e7, IPA 234311ff4e. For the Phone (3a); nothing names the Pro.
- milos: Adreno 810 nodes 3c8aaf4ec2, Iris video node 404c82d89e.
- lpass-va-macro SoundWire microphones: 7ae4e8bbf3.

## Released, newer than our 7.2 base
- v7.3: SoundWire SCP address paging for Qualcomm, 999f809047.
- v7.4: SoundWire page-register caching eb9ea1a0fa, WCD9378 SDCA codec 0c30b8ca84ae,
  UFS power-down during system suspend fb2a238f15.
- The SoundWire controller is built into our kernel (SOUNDWIRE_QCOM=y), so taking
  those two fixes means a rebuilt Image, not just modules.

## Pending
- WCD9378 mobile (non-SDCA) mode, v3, 2026-11-27: the A059P's codec mode. Handset
  mic capture reported working on the Fairphone 6. A reviewer asked for a split.
- USB3/DP combo PHY for Milos, v2, 2026-12-22 (Xilin Wu).
- Fairphone 6 touchscreen node, v3.

## milos-mainline
- milos-7.3.y: v7.3.7 plus work-in-progress camera support (CAMSS, CSIPHY).
- milos-7.2.y-wip-audio-speaker-only: Fairphone 6 speakers (AW88261 amplifiers;
  ours are TFA98xx, so only the sound card and DAI parts apply).

## Not found
- A TFA9873 driver or Qualcomm speaker protection support.
- Anything specific to the Phone (3a) Pro.

Our UFS node sets vccq (L5F) and vccq2 (L4F), as the A059P stock tree does.
Mainline's Phone (3a) node sets only vccq2.
