# Incoming patches: camera sensors, CAMSS/CCI, flash, prox/ALS, IMU/mag (A059P)

Collected 2026-12-28 for A059P (Nothing Phone 3a Pro, SM7635/Milos). Scope: IMX sensor
drivers, CAMSS/CCI, flash and proximitY/ALS, IMU and magnetometer on the shared sensor
bus. SoC DTS, audio, modem, storage/display and power are peers' files.

Base for verdicts: `docs/UPSTREAM.md` (duplicates skipped) and the kernel base
ae506b2c9129. Nothing here is applied. "APPLY" = worth a rebase test, "SKIP" = recorded
only. Sensor model IDs are not in any public source for this device: the vendor
camera devicetree (`supercontra-camera-sensor.dtsi`, NothingOSS
android_kernel_msm-6.1_nothing_sm7635, branch sm7635/c/mr) gives only supplies,
CCI master, CSIPHY index and MCLK. Rear main runs cam_vdig 1.008 V (Sony IMX class);
front and ultra-wide run 1.2 V. `pmos-a059p/pmos3a/CAMERA-PLAN.md` assumes IMX355
(ultra-wide) and s5kjn1 (tele), so the IMX355/s5kjn1/s5kkd1 entries below are
selected on that basis, not on a confirmed module ID.

## Files

01-milos-cci-bindings.patch — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260320-milos-cci-v2-1-1947fc83f756@fairphone.com/ — 2026-03-20 — APPLY: qcom-cci Milos compatible, mainlined, absent from our base.
02-milos-cci-dtsi-busses.patch — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260320-milos-cci-v2-2-1947fc83f756@fairphone.com/ — 2026-03-20 — APPLY: CCI0/CCI1 nodes, the bus every sensor and EEPROM sits on.
03-milos-cci-fp6-eeproms.patch — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260320-milos-cci-v2-3-1947fc83f756@fairphone.com/ — 2026-03-20 — APPLY: worked example of EEPROM children on a Milos CCI bus; FP6 nodes need re-addressing for A059P.
04-cci-opp-table-bindings.patch — https://patchwork.kernel.org/project/linux-media/patch/20261223-msm8952-camss-support-v2-1-840b98d8183a@mainlining.org/ — 2026-12-22 — SKIP: OPP tables for CCI; the Milos CCI nodes carry no OPP table yet.
05-cci-only-i2c-bus-nodes.patch — https://patchwork.kernel.org/project/linux-media/patch/20261223-msm8952-camss-support-v2-2-840b98d8183a@mainlining.org/ — 2026-12-22 — APPLY: qcom-cci must not treat non-bus children as buses; robustness for our overlay-heavy trees.
06-cci-msm8952-compatible.patch — https://patchwork.kernel.org/project/linux-media/patch/20261223-msm8952-camss-support-v2-4-840b98d8183a@mainlining.org/ — 2026-12-22 — SKIP: MSM8952-only compatible, recorded for the pattern.
07-camcc-icc-bindings.patch — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260501-milos-camcc-icc-v2-2-bb83c1256cc3@fairphone.com/ — 2026-05-01 — APPLY: documents the icc path camcc needs before CAMSS_TOP_GDSC can be voted.
08-camcc-icc-gdsc-vote.patch — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260501-milos-camcc-icc-v2-4-bb83c1256cc3@fairphone.com/ — 2026-05-01 — APPLY: camcc votes its icc path; without it camera power collapse is unsafe.
09-camcc-icc-dts.patch — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260501-milos-camcc-icc-v2-5-bb83c1256cc3@fairphone.com/ — 2026-05-01 — APPLY: milos dtsi interconnects for camcc (overlaps peer SoC DTS scope, see it before applying).
10-camss-dev-err-probe.patch — https://patchwork.kernel.org/project/linux-media/patch/20261222232751.2767897-1-vladimir.zapolskiy@linaro.org/ — 2026-12-22 — APPLY: probe errors become real -EPROBE_DEFER messages, which is what bring-up logs need.
11-s5kjn1-crop-height-fix.patch — https://patchwork.kernel.org/project/linux-media/patch/20261215-s5kjn1-crop-height-v1-1-74fe4a391b8e@gmail.com/ — 2026-12-15 — APPLY: get_selection crop off-by-something on the assumed tele sensor.
12-s5kjn1-19m2-mclk.patch — https://patchwork.kernel.org/project/linux-media/patch/20260801143125.267054-2-danila@mainlining.org/ — 2026-08-01 — APPLY: 19.2 MHz MCLK, exactly the A059P sensor clock rate.
13-imx355-ccs-defs-1of2.patch — https://patchwork.kernel.org/project/linux-media/patch/20261217-imx355-ccsify-v3-1-b622a513b5c1@ixit.cz/ — 2026-12-17 — APPLY: drops duplicated register defines from imx355.
14-imx258-ccs-defs-2of2.patch — https://patchwork.kernel.org/project/linux-media/patch/20261217-imx355-ccsify-v3-2-b622a513b5c1@ixit.cz/ — 2026-12-17 — APPLY: companion half of 13, touches imx258 only; keep both or neither.
15-imx355-cci-reg-helpers.patch — https://patchwork.kernel.org/project/linux-media/patch/20260715-media-imx355-v4-14-f7f966fb9ffd@raspberrypi.com/ — 2026-07-15 — SKIP: CCI regmap conversion from the 21-part v4 series; overlaps 13/14, revisit after those land.
16-ov13b10-get-selection.patch — https://patchwork.kernel.org/project/linux-media/patch/20261220-ov13b10-ov8856-get-selection-v3-1-4ac935296ce1@gmail.com/ — 2026-12-20 — APPLY: get_selection pad op; ov13b10 is the FP6 main sensor, so this is the cheapest sensor to test capture on first.
17-ov13b10-power-leak-remove.patch — https://patchwork.kernel.org/project/linux-media/patch/20260928140216.2396160-1-congnt264@gmail.com/ — 2026-09-28 — APPLY: fixes a rail left on at unbind, hurts repeated probe tests.
18-mmc5603-bindings.patch — https://patchwork.kernel.org/project/linux-iio/patch/20261203165654.54866-2-gerard@teslabs.com/ — 2026-12-03 — APPLY: binding for MMC5603/MMC5633 (v6 1/4; parts 2-4 are not on patchwork).
19-mmc5603-driver.patch — https://patchwork.kernel.org/project/linux-iio/patch/20251003000731.22927-1-fluturel.adrian@gmail.com/ — 2025-10-03 — APPLY: standalone MMC5603 driver; superseded in practice by the v6 series, kept because parts 2-4 are missing.
20-ak09918-sensitivity-scale.patch — https://patchwork.kernel.org/project/linux-iio/patch/20261215-ak8975-ak09918-asa-v1-1-5232d95399cc@gmail.com/ — 2026-12-14 — APPLY: wrong scale for AK09918; only useful if the magnetometer is an AKM part.
21-lsm6dsx-ts-fallback.patch — https://patchwork.kernel.org/project/linux-iio/patch/20261125-st-lsm6dsx-ts-fallback-v2-1-ea0ea2512070@advisoft.co.nz/ — 2026-11-24 — APPLY: timestamp sensitivity fallback, affects ASM330LHH class parts through st_lsm6dsx, no per-part patch needed.

## Gaps that look unfixed upstream

- No posted CAMSS Milos series at all (patchwork linux-media/linux-arm-msm clean). TFE665/CSID665/CSIPHY v2.2.1 and the `CAMSS_MILOS` resources exist only in milos-mainline/linux `milos-7.3.y` (camss-vfe-665.c, lane_regs_milos, commit 9a87e7477 enabling FP6 cameras). Nothing for A059P.
- No imx896 driver upstream (FP6 front camera node references it, driver absent), no imx896 binding.
- No proximity/ALS driver or node for this device anywhere; vendor tree names no part. VD628x flicker sensor compatible exists in the vendor DT for other devices only.
- Flash: no lm36011 patch on patchwork in the window; the driver is mainline, PMXR2230 flash is already in-tree, so only DT work is missing.
- s5kkd1 has a driver but no patch traffic; assumed macro sensor is untested upstream.
- Magnetometer/IMU part IDs unconfirmed: no vendor sensor devicetree is public, so 18-21 are class-level placeholders.
