# A059P audio: upstream patch collection (2026-12-28)

Scope: WCD9378 codec, TFA9873 smart amp and its protection, ASoC machine driver,
ADSP/APM/q6 (AudioReach) routing, speaker and mic paths. Nothing here is applied —
each file is a verbatim mbox or patch as fetched.

Read `docs/UPSTREAM.md` first: it already records that the WCD9378 SDCA codec
(0c30b8ca84ae, v7.4) and the SoundWire SCP paging fixes are released, that the
mobile/non-SDCA codec mode is the A059P's mode, and that no TFA9873 driver or
Qualcomm speaker-protection support was found. `docs/PHONE-FEATURE-AUDIT.md` was
not present on `main` at collection time, so nothing was skipped on its account.

Base of truth for "already merged": torvalds/linux master. `sound/soc/codecs/
wcd9378-sdca.c` and the MI2S clock control in `sound/soc/qcom/qdsp6/
q6apm-lpass-dais.c` are in master; `wcd9378.c`, `tfa9873.c` and any Milos machine
driver are not.

## WCD9378 codec

- `20260706-wcd9378-codec-v1-00of03-cover.mbox` — https://lore.kernel.org/all/20260706192229.144137-1-jorijnvdgraaf@catcrafts.net/ — 2026-07-06 — skip: superseded by v2.
- `20260706-wcd9378-codec-v1-02of03-bindings.mbox` — https://lore.kernel.org/all/20260706192229.144137-3-jorijnvdgraaf@catcrafts.net/ — 2026-07-06 — skip: superseded by v2/v3.
- `20260706-wcd9378-codec-v1-03of03-tx-capture.mbox` — https://lore.kernel.org/all/20260706192229.144137-4-jorijnvdgraaf@catcrafts.net/ — 2026-07-06 — skip: superseded by v2.
- `20260729-wcd9378-codec-v2-00of02-cover.mbox` — https://lore.kernel.org/all/20260729000649.263426-1-jorijnvdgraaf@catcrafts.net/ — 2026-07-29 — skip: superseded by v3, but keeps the TX/capture rationale.
- `20260729-wcd9378-codec-v2-02of02-tx-capture.mbox` — https://lore.kernel.org/all/20260729000649.263426-3-jorijnvdgraaf@catcrafts.net/ — 2026-07-29 — skip: folded into the v3 non-SDCA patch.
- `20261127-wcd9378-nonsdca-v3-00of02-cover.mbox` — https://lore.kernel.org/all/20261127-b4-wcd9378-v3-v3-0-397e5ba2da55@oss.qualcomm.com/ — 2026-11-27 — apply: states the A059P is on the mobile (non-SDCA) fusing and names SM7635.
- `20261127-wcd9378-nonsdca-v3-01of02-bindings.mbox` — https://lore.kernel.org/all/20261127-b4-wcd9378-v3-v3-1-397e5ba2da55@oss.qualcomm.com/ — 2026-11-27 — apply: `qcom,sdca-compliant` property for the mobile fusing.
- `20261127-wcd9378-nonsdca-v3-02of02-mobile-mode.mbox` — https://lore.kernel.org/all/20261127-b4-wcd9378-v3-v3-2-397e5ba2da55@oss.qualcomm.com/ — 2026-11-27 — apply: capture and playback on the mobile fusing, still unmerged.
- `20261203-wcd9378-defer-scp-init-v1.mbox` — https://lore.kernel.org/all/20261203-ak-gt-wcd9378-defer-scp-init-v1-1-33d834e8d307@oss.qualcomm.com/ — 2026-12-03 — skip: v2 replaces it.
- `20261214-wcd9378-defer-scp-init-v2.mbox` — https://lore.kernel.org/all/20261214-b4-wcd9378-defer-scp-init-v2-v2-1-cae48890a012@oss.qualcomm.com/ — 2026-12-14 — apply: non-SDCA needs SCP init at attach, not probe.
- `20261205-sdca-jack-detect-00of02-cover.mbox` — https://lore.kernel.org/all/20261205-b4-sdca-wcd9378-jack-v1-0-60ec9bff39ea@oss.qualcomm.com/ — 2026-12-05 — skip: headset jack only; the A059P has no analogue jack.
- `20261205-sdca-jack-detect-01of02-jack-ops.mbox` — https://lore.kernel.org/all/20261205-b4-sdca-wcd9378-jack-v1-1-60ec9bff39ea@oss.qualcomm.com/ — 2026-12-05 — skip: SDCA core plumbing, no A059P path.
- `20261205-sdca-jack-detect-02of02-wcd9378-ge35.mbox` — https://lore.kernel.org/all/20261205-b4-sdca-wcd9378-jack-v1-2-60ec9bff39ea@oss.qualcomm.com/ — 2026-12-05 — skip: MBHC GE 35 interrupt, headphones only.
- `20260925-tambora-sdca-codec-v5-00of07-cover.mbox` — https://lore.kernel.org/all/20260925161049.758913-1-srinivas.kandagatla@oss.qualcomm.com/ — 2026-09-25 — skip: merged in v7.4 as 0c30b8ca84ae, already in the base.
- `20261128-soundwire-sdca-cascade-class0.mbox` — https://lore.kernel.org/all/20261128-sdw-sdca-cascade-v1-1-a97540779103@oss.qualcomm.com/ — 2026-11-28 — apply: the codec puts two devices on the bus and one reports class_id 0.

## TFA9873 speaker amplifier and protection

- `20261213-aries-tfa9873-v1-03of11-bindings.mbox` — https://lore.kernel.org/all/20261213-aries-audio-v1-3-686258d9d0d8@yahoo.com/ — 2026-12-13 — skip: superseded by v2/v3.
- `20261213-aries-tfa9873-v1-10of11-codec.mbox` — https://lore.kernel.org/all/20261213-aries-audio-v1-10-686258d9d0d8@yahoo.com/ — 2026-12-13 — skip: superseded by v3, kept for the "no on-chip DSP" note.
- `20261216-aries-tfa9873-v3-00of16-cover.mbox` — https://lore.kernel.org/all/20261217-aries-audio-v3-0-d756b6ec56c3@yahoo.com/ — 2026-12-16 — apply: live series, rebased onto tfa9865, NXP container board settings.
- `20261216-aries-tfa9873-v3-07of16-bindings.mbox` — https://lore.kernel.org/all/20261217-aries-audio-v3-7-d756b6ec56c3@yahoo.com/ — 2026-12-16 — apply: TFA9873/TFA9874 compatibles under `nxp,tfa9865`.
- `20261216-aries-tfa9873-v3-15of16-codec.mbox` — https://lore.kernel.org/all/20261217-aries-audio-v3-15-d756b6ec56c3@yahoo.com/ — 2026-12-16 — apply: the amp driver itself; no protection beyond a status/DSP interface check.
- `20261216-sashiko-review-tfa9873-codec.mbox` — https://lore.kernel.org/all/sashiko-outbox-273465@kernel.org/ — 2026-12-16 — reference: review points that will change before merge.

## Machine driver, MI2S and DAI plumbing

- `20260224-milos-mainline-machine-driver-milos.patch` — https://github.com/milos-mainline/linux/commit/0c15e5c9b2f0 — 2026-02-24 — apply: `qcom,milos-sndcard` in sc8280xp.c; not upstream, carried on milos-mainline.
- `20260224-milos-mainline-sound-card-binding.patch` — https://github.com/milos-mainline/linux/commit/cfe45577200e — 2026-02-24 — apply: the matching sound-card binding entry.
- `20260705-milos-mainline-q6apm-dais-start-graph-at-prepare.patch` — https://github.com/milos-mainline/linux/commit/2c944072c2a5 — 2026-07-05, FROMLIST RFC, local only — apply: an amp powered by DAPM needs a running bit clock at prepare.
- `20260724-q6apm-lpass-dais-01of03-dai-subnode-binding.mbox` — https://lore.kernel.org/all/20260724182446.1484894-2-mohammad.rafi.shaik@oss.qualcomm.com/ — 2026-07-24 — skip: merged (766f3f79c312 series).
- `20260724-q6apm-lpass-dais-02of03-mi2s-clock-control.mbox` — https://lore.kernel.org/all/20260724182446.1484894-3-mohammad.rafi.shaik@oss.qualcomm.com/ — 2026-07-24 — skip: merged; already drives MCLK/BCLK for third-party codecs on MI2S.
- `20260724-sc8280xp-04of04-board-specific-config.mbox` — https://lore.kernel.org/all/20260724182446.1484894-4-mohammad.rafi.shaik@oss.qualcomm.com/ — 2026-07-24 — skip: merged; supplies the per-board widgets/routes hook the Milos card uses.

## ADSP / AudioReach / APM

- `20251008-audioreach-speaker-protection-v3-01of02.mbox` — https://lore.kernel.org/all/20251008104448.117167-3-krzysztof.kozlowski@linaro.org/ — 2025-10-08 — skip: merged (v4); base SP module is in master.
- `20261216-audioreach-sp-v6-00of25-cover.mbox` — https://lore.kernel.org/all/20261216080323.19893-1-srinivas.kandagatla@oss.qualcomm.com/ — 2026-12-16 — reference: the whole SP-on-AudioReach design, WSA88xx only.
- `20261216-audioreach-sp-v6-10of25-control-links.mbox` — https://lore.kernel.org/all/20261216080323.19893-11-srinivas.kandagatla@oss.qualcomm.com/ — 2026-12-16 — reference: codec-to-codec control links in graphs.
- `20261216-audioreach-sp-v6-12of25-vi-calibration-events.mbox` — https://lore.kernel.org/all/20261216080323.19893-12-srinivas.kandagatla@oss.qualcomm.com/ — 2026-12-16 — reference: per-speaker VI calibration run; the hook a TFA equivalent would need.
- `20261216-audioreach-sp-v6-13of25-s32le-format.mbox` — https://lore.kernel.org/all/20261216080323.19893-13-srinivas.kandagatla@oss.qualcomm.com/ — 2026-12-16 — reference: S32_LE on q6apm-dai for the VI capture path.
- `20261216-audioreach-sp-v6-20of25-live-t0-readback.mbox` — https://lore.kernel.org/all/20261216080323.19893-20-srinivas.kandagatla@oss.qualcomm.com/ — 2026-12-16 — reference: live speaker temperature readback.
- `20261216-audioreach-sp-v6-21of25-calibration-state-control.mbox` — https://lore.kernel.org/all/20261216080323.19893-21-srinivas.kandagatla@oss.qualcomm.com/ — 2026-12-16 — reference: the "Speaker Protection Calibrate" mixer trigger.
- `20261119-q6apm-dai-shikra-compatible-binding.mbox` — https://lore.kernel.org/all/20261119164705.1594066-2-mohit.sharma@oss.qualcomm.com/ — 2026-11-19 — skip: Shikra only, pattern reference.
- `20261214-q6apm-spf-ready-wait-v12.mbox` — https://lore.kernel.org/all/20261214-q6apm-silent-v12-1-47fb34dd7192@163.com/ — 2026-12-14 — apply: keep the SPF readiness wait, drop the boot-time log spam.
- `20261214-q6apm-callback-after-drvdata-v7-02of02.mbox` — https://lore.kernel.org/all/20261214-apr-v6-v7-2-c107a68a654d@163.com/ — 2026-12-14 — apply: install the APM callback only once driver data exists, avoids an early NULL deref.

## Vendor and downstream trees

- `20260804-pmos-3a-audio-i2c-tfa9873-vendor-derived.dts` — https://github.com/qu33rl1nk/pmos-nothing-phone-3a/blob/HEAD/pmos3a/display/3a-audio-i2c.dts — retrieved 2026-12-28 — reference: the stock I2C wiring (amps at 0x34/0x35, resets GPIO141/142 active high, no IRQ) with `tfa,tfa98xx` nodes as actually used on the A059P.
- `20260804-pmos-audioreach-vendor-capi-amdb-modules.patch` — https://github.com/qu33rl1nk/pmos-nothing-phone-3a/blob/HEAD/pmos3a/kernel/0003-asoc-qcom-audioreach-vendor-modules-from-firmware.patch — retrieved 2026-12-28 — apply (plain unified diff, not a git patch): registers firmware AMDB modules and calibrates 0x17xxxxxx CAPI modules — the only existing route to TFA9873 protection through the ADSP (Goodix tfadsp).

## Not found, searched

- No upstream TFA9873 protection: the v6 AudioReach SP work senses V/I on the WSA amplifiers themselves, so a TFA9873 board gets no protection from it.
- No milos/sm7635 machine driver upstream (only the milos-mainline carry); no Milos sound-card binding entry.
- `NothingOSS/android_kernel_msm-6.1_nothing_sm7635` branch `sm7635/v/mr` has no techpack audio tree and no TFA9873 or WCD9378 source, only the upstream copies; audio drivers live in the stock tree's out-of-tree vendor modules.
- No TFA9873 patch on linux-arm-msm or the ASoC lists other than the aries MT6983 series above.
