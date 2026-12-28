# Upstream storage/display candidates (A059P)

One line per file: file, source URL, date, verdict. Nothing here is applied.
apply = fits (rebase needed where context drifted); skip = duplicate or superseded; reference = vendor or fork code to study.

- `001-ufs-milos-hc-bindings-merged.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20260112-milos-ufs-v2-2-d3ce4f61f030@fairphone.com/ - 2026-01-12 - skip, merged in 7.3 base
- `002-ufs-milos-phy-bindings-merged.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20260112-milos-ufs-v2-3-d3ce4f61f030@fairphone.com/ - 2026-01-12 - skip, merged in 7.3 base
- `003-ufs-milos-phy-driver-merged.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20260112-milos-ufs-v2-4-d3ce4f61f030@fairphone.com/ - 2026-01-12 - skip, merged in 7.3 base
- `004-ufs-qcom-powerdown-suspend-milos.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261005-milos-ufs-suspend-v1-1-a6f8b89d5b63@pm.me/ - 2026-10-05 - apply later, v7.4, conflicts on the 7.2 base
- `005-ufs-qcom-mode-max-cfg-bw.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20240903063709.4335-1-quic_mapa@quicinc.com/ - 2024-09-03 - apply after rebase, conflicts here
- `006-ufs-qcom-fixup-dev-quirks-delay-lpm.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20240903131546.1141-1-quic_mapa@quicinc.com/ - 2024-09-03 - apply after rebase, conflicts here
- `007-ufs-qcom-wrapped-keys-v13.patch` - https://patchwork.kernel.org/project/linux-scsi/patch/20250404231533.174419-4-ebiggers@kernel.org/ - 2025-04-04 - reference only, 3/3 of a 3-patch set (needs core)
- `008-panel-raydium-rm69220-bindings-v4.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20261001-asteroids-panel-support-v4-1-fb228194ad91@pm.me/ - 2026-10-02 - apply, leading candidate, bindings clean
- `009-panel-raydium-rm69220-driver-v4.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20261001-asteroids-panel-support-v4-2-fb228194ad91@pm.me/ - 2026-10-02 - apply after 008/015, conflicts on MAINTAINERS only
- `010-panel-raydium-rm69220-multi-transfer.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20261203051011.447841-4-hungen3108@gmail.com/ - 2026-12-03 - apply after 015, needs the multi-transfer API
- `011-dsi-phy-milos-bindings-v3.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20260501-milos-mdss-v3-1-58bfc58c0e13@fairphone.com/ - 2026-05-01 - apply
- `012-dsi-phy-milos-driver-v3.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20260501-milos-mdss-v3-6-58bfc58c0e13@fairphone.com/ - 2026-05-01 - apply after 011, conflicts on dsi_phy.c context
- `013-mdss-milos-driver-v3.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20260501-milos-mdss-v3-7-58bfc58c0e13@fairphone.com/ - 2026-05-01 - apply, needed to bind the panel
- `014-dpu-milos-driver-v3.patch` - https://patchwork.kernel.org/project/dri-devel/patch/20260501-milos-mdss-v3-8-58bfc58c0e13@fairphone.com/ - 2026-05-01 - apply, needed for scanout
- `015-mipi-dsi-multi-batch-transfer.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261129130026.581466-2-vlwwwwww@gmail.com/ - 2026-11-29 - apply first, prerequisite for 010
- `016-mipi-dsi-dsc-all-slices-flag.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20260318-dsi-dsc-slice-per-pkt-v2-1-0a1b316f8250@pm.me/ - 2026-03-18 - apply, DSC slice handling
- `017-touch-nvt-ts-transport-ops-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-2-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply first of the v5 set
- `018-touch-nvt-ts-split-core-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-1-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply second
- `019-touch-nvt-ts-spi-support-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-3-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply after 017/018, conflicts on Makefile/Kconfig here
- `020-touch-nvt-ts-spi-bindings-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-4-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply with 019
- `021-touch-nvt-ts-nt36536-decode-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-5-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply, packet format for newer chips
- `022-touch-nvt-ts-nt36536-compatible-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-6-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply if the chip is NT36536 class
- `023-touch-nvt-ts-noflash-fw-download-v5.patch` - https://patchwork.kernel.org/project/linux-input/patch/20261202091015.4003538-7-xiaqinghuan@mail.ustc.edu.cn/ - 2026-12-02 - apply after 021, conflicts in the binding here
- `024-touch-nt36672a-spi-rfc-bindings.patch` - https://patchwork.kernel.org/project/linux-input/patch/20260911-ginkgo-submission-final-v1-5-0e68e63a18d4@gmail.com/ - 2026-09-11 - skip, older RFC, superseded by 017-023
- `025-touch-nt36672a-spi-rfc-driver.patch` - https://patchwork.kernel.org/project/linux-input/patch/20260911-ginkgo-submission-final-v1-6-0e68e63a18d4@gmail.com/ - 2026-09-11 - skip, older RFC, superseded by 017-023
- `026-touch-nvt-ts-e7t-bindings.patch` - https://patchwork.kernel.org/project/linux-input/patch/20260121214141.36858-2-morf3089@gmail.com/ - 2026-01-21 - apply, e7t variant bindings
- `027-touch-nvt-ts-e7t-driver.patch` - https://patchwork.kernel.org/project/linux-input/patch/20260121214141.36858-3-morf3089@gmail.com/ - 2026-01-21 - apply, e7t variant support
- `028-typec-pmic-glink-milos-compatible.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20250713-sm7635-fp6-initial-v2-11-e8f9a789505b@fairphone.com/ - 2025-07-13 - skip, already in base
- `029-typec-fsa4480-keep-usb2-dp-only.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261022165143.1327-1-26rote@gmail.com/ - 2026-10-22 - skip, already in base
- `030-typec-qcom-vbus-detect-bindings.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20260308-qcom-typec-shared-vbus-v1-1-7d574b91052a@pm.me/ - 2026-03-08 - apply later, RFC, needs 031
- `031-typec-qcom-shared-vbus-detect.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20260308-qcom-typec-shared-vbus-v1-2-7d574b91052a@pm.me/ - 2026-03-08 - apply later, RFC
- `032-typec-pmic-glink-orientation-gpios.patch` - https://patchwork.kernel.org/project/linux-arm-msm/patch/20240409-hdk-orientation-gpios-v2-1-658efd993987@linaro.org/ - 2024-04-09 - skip, merged since v6.11
- `033-haptics-rt6010-pmos-3a-driver.patch` - https://github.com/qu33rl1nk/pmos-nothing-phone-3a/commit/3091ae5c2a123fadc2229aa683a8c11b64bddf94 - 2026-10-29 - reference, FF driver untested on phone
- `034-haptics-rt6010-cmf-mainline.patch` - https://github.com/rajmahavir/cmf-mainline/commit/c93f3bf0bbc661213bf1453f83ec70ab95a099df - 2026-12-21 - reference, CMF fork driver
- `035-haptics-rt6010-vendor-android.patch` - https://github.com/Nothing-3A-Development/android_kernel_nothing_sm7635/commit/7be5e50a243c245166a9f228de72b13d5dbdd417 - 2026-11-10 - reference, stock GPL driver for register/RAM map
- `036-touch-nt36672c-spi-vendor-driver.patch` - https://github.com/psyclyx/drivers/commit/961fe796d0ab72052bcf9da1a - 2026-12-21 - reference, vendor NT36672C SPI driver

## Gaps that look unfixed upstream

- No A059P (Pro) device tree or board file anywhere upstream; only the 3a and FP6.
- RM69220 panel driver is at v4 and unreviewed since 2026-10-02; no ACK, not in next.
- Milos MDSS/DSI-PHY/DPU series sat at v3 since 2026-05-01; no panel binds without it.
- Novatek SPI transport is v5 (2026-12-02) and unmerged; the in-tree driver is I2C-only.
- The A059P touch controller model is not documented in the repo; Pro stock DTS uses
  focaltech fts_ts, and the 3a port uses ft3683g. Novatek material is kept for the
  3a-class NT36672 panels, not confirmed for this unit.
- No mainline RT6010 haptics driver; only fork and vendor code.
- UFS ICE/HWKM wrapped-key support is only 3/3 here, and the board still needs the
  firmware key state.
