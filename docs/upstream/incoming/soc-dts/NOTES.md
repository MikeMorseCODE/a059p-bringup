# Upstream queue: SM7635 / Milos SoC platform bring-up

Collected 2026-12-28 for the Nothing Phone (3a) Pro (A059P).

Scope: SM7635 (Milos) device tree, pinctrl, clocks and GCC, regulators/PMIC,
RPMh, interconnect and TSENS. Peer threads own audio, modem, storage/display,
camera/sensors and power. Nothing here was applied to the tree.

Baseline: milos-mainline/linux `milos-7.2.y` tip ae506b2c9129 (2026-09-18), the
tree this device builds from. "in base" means already present there, so a patch
carrying it is a no-op. "after base" means the commit is upstream but newer than
the base and would have to be backported.

Sources checked: patchwork linux-arm-msm and linux-pm projects (patchwork.kernel.org),
linux-next `next` tree at git.kernel.org, milos-mainline/linux branch list,
qu33rl1nk/pmos-nothing-phone-3a, rootstockos/UniXNU-asteroids, GitHub repo search.
lore.kernel.org and lkml.kernel.org answer 403 to automated clients (Anubis), so
each file below is the real patchwork mbox, which is the archive copy of the mail
and carries the original From/Subject/Message-ID/date.

Key findings:

- No A059P / "asteroidspro" device tree exists upstream, in linux-next, in
  milos-mainline, or in the public pmOS Nothing ports. The nearest board is
  milos-nothing-asteroids (Phone 3a, same SM7635). A Pro DTS is local work only.
- The whole SoC platform (GCC/CAMCC/DISPCC/GPUCC/VIDEOCC, TCSRCC, RPMHCC, RPMPD,
  interconnect, TLMM + LPASS LPI pinctrl, TSENS) is merged in mainline before the
  base and already present. There is no pending SoC platform patch set to take
  except the handful flagged "apply candidate" / "backport candidate" below.
- Nothing pending exists for TSENS beyond the binding, which is in base; Milos
  reuses the tsens-v2 driver. Same for regulators: the PMIC dtsi files
  (pm7550, pmiv0104, pm8550vs) are in base and the SoC has no rpmh-regulator
  driver work of its own.
- Files marked "backport candidate" are real fixes/node additions merged after
  the base, mostly the Nothing-asteroids Wi-Fi/BT/IPA/panel/UFS enablement and
  the GPU/VPU/USB3-DP PHY nodes. The Pro needs the equivalent enablement.
- The A059P PM8550B node has regulators only: no typec, usb-vbus, adc-tm5,
  battery/connector thermal zones or wakeup-source. That is DTS work here, fed by
  the power thread's bindings and drivers (see the PM8550B section below).
- Eliza (SM7635 sibling) entries are reference only; they show how the shared
  PDC, TSENS and LPI blocks are wired, but the drivers are separate files.

## dts: PM8550B node (fed by the power thread)

The A059P board node needs a full PM8550B instantiation, not just regulators.
`pm8550b.dtsi` in base carries only temp-alarm, GPIOs and the eUSB2 repeater, and
`milos-nothing-asteroids.dts` never includes it at all. Missing for the Pro DTS:

- `typec` child (`qcom,pm8550b-typec`, role switch, `wakeup-source`) + PD PHY
- `usb-vbus` regulator child for OTG boost
- `adc-tm5` channels for the pack thermistor and connector temperature
- `bcl` sensor node (soft/hard OCP thresholds)
- battery and connector `thermal-zones` plus cooling maps
- `:pm8550b` PMIC GLINK / UCSI side is the power thread's driver work, not DTS

Those patches are the power thread's, on `room/upstream-power-78926137` under
`docs/upstream/incoming/power/` (`pmic-spmi/20261125-04-pm8550b-typec-vbus-nodes`,
`pmic-spmi/20261120-03-usb-vbus-regulator-pm8550b`,
`pd-charger/20261228-13-typec-bindings-wakeup-source`,
`battery-thermal/20261123-07-pm8550-bcl-sensor-node`,
`battery-thermal/20260526-01-adc-tm5-gen3-bindings`). None of it is in base;
`qcom-pmic-typec` also needs their pending typec/pdphy series before a typec
node does anything.


## Overlap with peer threads

- `pmdomain qcom,rpmpd` + `rpmhpd` (14146468/14146469) and the PDC binding
  (14343750) sit here as well; the power thread can skip re-collecting them,
  both are in base and need no action.
- PDC reg-size fixes (14520475, 14520479) are in this queue because the node is
  in milos.dtsi; they also touch the power/PDC area, so coordinate before taking.
- Display peer: MDSS/DSI/DPU driver patches are theirs; the `arm64: dts: qcom:
  milos: Add display (MDSS)` node patch is in this queue and already in base.
- Storage peer: ICE/UFS dtsi patches here are only the SoC-side nodes, all in base.
- Power peer owns the PM8550B typec/VBUS/BCL/ADC-TM patches on their branch.
- Camera/sensors peer owns the CCI bus and camcc interconnect patches on theirs.

Format: file - mail date - submitter - source - verdict - note.

## dts

- `p14343755-dts-add-initial-milos-dtsi.patch` - 2025-12-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14343755/ - skip — merged upstream before base - [v4,8/9] arm64: dts: qcom: Add initial Milos dtsi
- `p14355535-dts-milos-add-mdss.patch` - 2025-12-19 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14355535/ - skip — superseded by merged MDSS series (14550490) - [RFC,5/6] arm64: dts: qcom: milos: Add MDSS
- `p14355534-dts-milos-fairphone-fp6-enable-panel.patch` - 2025-12-19 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14355534/ - skip — Fairphone 6 board, superseded by merged panel series - [RFC,6/6] arm64: dts: qcom: milos-fairphone-fp6: Enable panel
- `p14385201-dts-milos-add-wcn6750-wifi-node.patch` - 2026-01-16 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14385201/ - skip — superseded by a later revision - [3/5] arm64: dts: qcom: milos: Add WCN6750 WiFi node
- `p14422680-dts-milos-sort-pinctrl-subnodes-by-pins.patch` - 2026-02-13 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14422680/ - skip — merged upstream before base - arm64: dts: qcom: milos: Sort pinctrl subnodes by pins
- `p14422703-dts-milos-fairphone-fp6-add-hall-effect-sensor.patch` - 2026-02-13 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14422703/ - skip — Fairphone 6 board, reference only - [v2] arm64: dts: qcom: milos-fairphone-fp6: Add Hall Effect sensor
- `p14457346-dts-milos-add-fastrpc-nodes.patch` - 2026-03-06 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14457346/ - skip — merged upstream before base - [1/2] arm64: dts: qcom: milos: Add fastrpc nodes
- `p14457345-dts-milos-add-adsp-gpr.patch` - 2026-03-06 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14457345/ - skip — merged upstream before base - [2/2] arm64: dts: qcom: milos: add ADSP GPR
- `p14457418-dts-milos-add-lpass-lpi-pinctrl-node.patch` - 2026-03-06 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14457418/ - skip — merged upstream before base - [4/4] arm64: dts: qcom: milos: Add LPASS LPI pinctrl node
- `p14479518-dts-milos-fix-gic-its-range-length.patch` - 2026-03-17 - Konrad Dybcio - https://patchwork.kernel.org/project/linux-arm-msm/patch/14479518/ - skip — merged upstream before base - [2/6] arm64: dts: qcom: milos: Fix GIC_ITS range length
- `p14481381-dt-bindings-arm-qcom-document-eliza-soc-and-its-mtp-board.patch` - 2026-03-18 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14481381/ - skip — separate Eliza SoC, reference only - [v3,1/3] dt-bindings: arm: qcom: Document Eliza SoC and its MTP board
- `p14481382-dts-introduce-eliza-soc-base-dtsi.patch` - 2026-03-18 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14481382/ - skip — separate Eliza SoC, reference only - [v3,2/3] arm64: dts: qcom: Introduce Eliza Soc base dtsi
- `p14483505-dts-milos-add-ufs-nodes.patch` - 2026-03-19 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14483505/ - skip — merged upstream before base - [v3,1/2] arm64: dts: qcom: milos: Add UFS nodes
- `p14483506-dts-milos-fairphone-fp6-enable-ufs.patch` - 2026-03-19 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14483506/ - skip — Fairphone 6 board, reference only - [v3,2/2] arm64: dts: qcom: milos-fairphone-fp6: Enable UFS
- `p14489970-dts-milos-reduce-rmtfs-mem-size-to-2-5mib.patch` - 2026-03-23 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14489970/ - skip — merged upstream before base - [v2,1/3] arm64: dts: qcom: milos: Reduce rmtfs_mem size to 2.5MiB
- `p14499577-dts-milos-add-missing-cx-power-domain-to-gcc.patch` - 2026-03-27 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14499577/ - skip — merged upstream before base - [2/2] arm64: dts: qcom: milos: Add missing CX power domain to GCC
- `p14505928-dts-milos-add-qfprom-efuse-node.patch` - 2026-04-01 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14505928/ - skip — merged upstream before base - [2/2] arm64: dts: qcom: milos: Add qfprom efuse node
- `p14510693-dts-milos-fairphone-fp6-add-vibrator-support.patch` - 2026-04-03 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14510693/ - skip — Fairphone 6 board, reference only - [v5] arm64: dts: qcom: milos-fairphone-fp6: Add vibrator support
- `p14511039-dts-milos-split-up-uart11-pinctrl.patch` - 2026-04-03 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14511039/ - skip — accepted before base, verify in base tree - [v2,4/7] arm64: dts: qcom: milos: Split up uart11 pinctrl
- `p14511042-dts-milos-add-wcn6755-wifi-node.patch` - 2026-04-03 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14511042/ - skip — accepted before base, verify in base tree - [v2,5/7] arm64: dts: qcom: milos: Add WCN6755 WiFi node
- `p14511041-dts-milos-fairphone-fp6-enable-bluetooth.patch` - 2026-04-03 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14511041/ - skip — Fairphone 6 board, reference only - [v2,6/7] arm64: dts: qcom: milos-fairphone-fp6: Enable Bluetooth
- `p14511043-dts-milos-fairphone-fp6-enable-wifi.patch` - 2026-04-03 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14511043/ - skip — Fairphone 6 board, reference only - [v2,7/7] arm64: dts: qcom: milos-fairphone-fp6: Enable WiFi
- `p14512563-dts-milos-add-qcrypto-nodes.patch` - 2026-04-06 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14512563/ - skip — merged upstream before base - [2/2] arm64: dts: qcom: milos: Add QCrypto nodes
- `p14519111-dts-milos-add-imem-node.patch` - 2026-04-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14519111/ - skip — merged upstream before base - [v3,2/2] arm64: dts: qcom: milos: Add IMEM node
- `p14519164-dts-milos-add-ipa-node.patch` - 2026-04-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14519164/ - skip — merged upstream before base - [v2,1/2] arm64: dts: qcom: milos: Add IPA node
- `p14519165-dts-milos-fairphone-fp6-enable-ipa.patch` - 2026-04-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14519165/ - skip — Fairphone 6 board, reference only - [v2,2/2] arm64: dts: qcom: milos-fairphone-fp6: Enable IPA
- `p14520475-dts-milos-fix-pdc-reg-size-to-single-apss-drv-region.patch` - 2026-04-10 - Mukesh Ojha - https://patchwork.kernel.org/project/linux-arm-msm/patch/14520475/ - apply candidate — under upstream review - [27/35] arm64: dts: qcom: milos: Fix PDC reg size to single APSS DRV region
- `p14520479-dts-milos-drop-unused-second-pdc-reg-entry.patch` - 2026-04-10 - Mukesh Ojha - https://patchwork.kernel.org/project/linux-arm-msm/patch/14520479/ - apply candidate — under upstream review - [31/35] arm64: dts: qcom: milos: Drop unused second PDC reg entry
- `p14526828-dts-milos-add-power-domain-and-iface-clk-for-ice-node.patch` - 2026-04-16 - Harshal Dev - https://patchwork.kernel.org/project/linux-arm-msm/patch/14526828/ - skip — merged upstream before base - [v5,12/13] arm64: dts: qcom: milos: Add power-domain and iface clk for ice node
- `p14527901-dts-milos-add-gx-clock-controller.patch` - 2026-04-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14527901/ - skip — merged upstream before base - [v3,3/3] arm64: dts: qcom: milos: Add GX clock controller
- `p14550490-dts-milos-add-display-mdss.patch` - 2026-05-01 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14550490/ - skip — merged upstream before base - [v3,9/9] arm64: dts: qcom: milos: Add display (MDSS)
- `p14561646-dts-milos-fairphone-fp6-add-supply-for-hall-effect-sensor.patch` - 2026-05-08 - Griffin Kroah-Hartman - https://patchwork.kernel.org/project/linux-arm-msm/patch/14561646/ - skip — Fairphone 6 board, reference only - [RFC,4/4] arm64: dts: qcom: milos-fairphone-fp6: add supply for Hall Effect sensor
- `p14596887-dts-milos-reduce-os-pdc-drv-span-to-0x10000.patch` - 2026-05-27 - Mukesh Ojha - https://patchwork.kernel.org/project/linux-arm-msm/patch/14596887/ - skip — merged upstream before base - [v2,22/24] arm64: dts: qcom: milos: Reduce OS PDC DRV span to 0x10000
- `p14609367-dts-milos-nothing-asteroids-drop-simplefb.patch` - 2026-06-03 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14609367/ - skip — merged upstream before base - arm64: dts: qcom: milos-nothing-asteroids: Drop simplefb
- `p14678168-dts-milos-add-osm-l3-node.patch` - 2026-07-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14678168/ - skip — merged with 14693881 OPP table; epss_l3 already in base - [2/4] arm64: dts: qcom: milos: add OSM L3 node
- `p14678169-dts-milos-add-cpu-interconnect-properties.patch` - 2026-07-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14678169/ - skip — merged with 14693881; CPU icc props already in base - [3/4] arm64: dts: qcom: milos: add CPU interconnect properties
- `p14678279-dts-milos-add-reset-for-sdhc-2.patch` - 2026-07-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14678279/ - skip — merged upstream before base - arm64: dts: qcom: milos: Add reset for sdhc_2
- `p14693625-dts-milos-add-cpu-to-ddr-bwmon-support.patch` - 2026-07-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14693625/ - skip — merged upstream before base - [2/2] arm64: dts: qcom: milos: Add CPU-to-DDR BWMON support
- `p14693881-dts-milos-add-cpu-opp-table-with-ddr-l3-bandwidths.patch` - 2026-07-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14693881/ - skip — merged upstream before base - [v2,2/2] arm64: dts: qcom: milos: add CPU OPP table with DDR & L3 bandwidths
- `p14734226-dts-milos-add-power-domains-for-camcc-and-videocc.patch` - 2026-08-06 - Taniya Das - https://patchwork.kernel.org/project/linux-arm-msm/patch/14734226/ - skip — merged upstream before base - [v10,03/10] arm64: dts: qcom: milos: Add power-domains for camcc and videocc
- `p14744367-dts-milos-fairphone-fp6-add-nfc.patch` - 2026-08-11 - Jorijn van der Graaf - https://patchwork.kernel.org/project/linux-arm-msm/patch/14744367/ - skip — Fairphone 6 board, reference only - [v5,6/6] arm64: dts: qcom: milos-fairphone-fp6: Add NFC
- `p14773382-dts-milos-disable-inline-crypto-engine-by-default.patch` - 2026-08-28 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14773382/ - skip — present in base, handled elsewhere - [08/11] arm64: dts: qcom: milos: Disable Inline Crypto Engine by default
- `p14812379-dts-milos-add-domain-idle-state-names.patch` - 2026-09-14 - Maulik Shah - https://patchwork.kernel.org/project/linux-arm-msm/patch/14812379/ - skip — domain idle-state-name already in base milos.dtsi - [01/31] arm64: dts: qcom: milos: Add domain idle state names
- `p14828115-dts-milos-fairphone-fp6-add-touchscreen.patch` - 2026-09-18 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14828115/ - skip — Fairphone 6 board, reference only - [v3,3/3] arm64: dts: qcom: milos-fairphone-fp6: Add touchscreen
- `p14862527-dts-milos-add-adreno-810-gpu-and-gmu-nodes.patch` - 2026-10-02 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14862527/ - backport candidate — merged after base - [v8] arm64: dts: qcom: milos: Add Adreno 810 GPU and GMU nodes
- `p14876676-dts-milos-fairphone-fp6-enable-display.patch` - 2026-10-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14876676/ - skip — Fairphone 6 board, reference only - [v4,4/4] arm64: dts: qcom: milos-fairphone-fp6: Enable display
- `p14900070-dts-milos-add-iris-vpu-v2-0.patch` - 2026-10-19 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14900070/ - backport candidate — merged after base - [v5] arm64: dts: qcom: milos: Add Iris VPU v2.0
- `p14928690-dts-milos-consolidate-ipa-properties.patch` - 2026-10-30 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14928690/ - backport candidate — merged after base - [v2,1/6] arm64: dts: qcom: milos: consolidate IPA properties
- `p14928693-dts-milos-nothing-asteroids-enable-ufs.patch` - 2026-10-30 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14928693/ - backport candidate — merged after base - [v2,2/6] arm64: dts: qcom: milos-nothing-asteroids: Enable UFS
- `p14928691-dts-milos-nothing-asteroids-enable-bluetooth.patch` - 2026-10-30 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14928691/ - backport candidate — merged after base - [v2,3/6] arm64: dts: qcom: milos-nothing-asteroids: Enable Bluetooth
- `p14928692-dts-milos-nothing-asteroids-enable-wifi.patch` - 2026-10-30 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14928692/ - backport candidate — merged after base - [v2,4/6] arm64: dts: qcom: milos-nothing-asteroids: Enable WiFi
- `p14928694-dts-milos-nothing-asteroids-enable-ipa.patch` - 2026-10-30 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14928694/ - backport candidate — merged after base - [v2,5/6] arm64: dts: qcom: milos-nothing-asteroids: Enable IPA
- `p14928695-dts-milos-nothing-asteroids-enable-panel.patch` - 2026-10-30 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14928695/ - backport candidate — merged after base - [v2,6/6] arm64: dts: qcom: milos-nothing-asteroids: Enable panel
- `p14980188-dts-milos-fairphone-fp6-enable-iris.patch` - 2026-11-13 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14980188/ - skip — Fairphone 6 board, reference only - arm64: dts: qcom: milos-fairphone-fp6: Enable Iris
- `p15042354-dts-milos-add-gem-noc-interconnect-for-adreno-smmu.patch` - 2026-12-01 - Bibek Kumar Patro - https://patchwork.kernel.org/project/linux-arm-msm/patch/15042354/ - apply candidate — new on list - [v5,18/21] arm64: dts: qcom: milos: Add GEM_NOC interconnect for adreno SMMU
- `p15079193-dts-milos-fairphone-fp6-enable-gpu.patch` - 2026-12-11 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/15079193/ - skip — Fairphone 6 board, reference only - arm64: dts: qcom: milos-fairphone-fp6: Enable GPU
- `p15084912-dts-milos-use-hex-for-fastrpc-compute-cb-unit-addresses.patch` - 2026-12-13 - Shawn Guo - https://patchwork.kernel.org/project/linux-arm-msm/patch/15084912/ - apply candidate — cosmetic, do not take alone - [09/14] arm64: dts: qcom: milos: Use hex for fastrpc compute-cb unit addresses
- `p15118066-dts-milos-add-the-usb3-dp-combo-phy.patch` - 2026-12-22 - Xilin Wu - https://patchwork.kernel.org/project/linux-arm-msm/patch/15118066/ - apply candidate — new on list - [v2,3/3] arm64: dts: qcom: milos: Add the USB3/DP combo PHY

## pinctrl

- `p14131706-dt-bindings-pinctrl-document-the-sm7635-top-level-mode-multiplexer.patch` - 2025-06-25 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14131706/ - skip — present in base, handled elsewhere - [1/2] dt-bindings: pinctrl: document the SM7635 Top Level Mode Multiplexer
- `p14131707-pinctrl-qcom-add-sm7635-pinctrl-driver.patch` - 2025-06-25 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14131707/ - skip — present in base, handled elsewhere - [2/2] pinctrl: qcom: Add SM7635 pinctrl driver
- `p14149500-pinctrl-qcom-spmi-add-pmiv0104.patch` - 2025-07-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14149500/ - skip — present in base, handled elsewhere - [v2,3/4] pinctrl: qcom: spmi: Add PMIV0104
- `p14149499-dt-bindings-pinctrl-qcom-pmic-gpio-add-pmiv0104-support.patch` - 2025-07-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14149499/ - skip — present in base, handled elsewhere - [v2,2/4] dt-bindings: pinctrl: qcom,pmic-gpio: Add PMIV0104 support
- `p14424686-dt-bindings-pinctrl-document-the-eliza-top-level-mode-multiplexer.patch` - 2026-02-16 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14424686/ - skip — separate Eliza SoC, in base - [v3,1/2] dt-bindings: pinctrl: document the Eliza Top Level Mode Multiplexer
- `p14424687-pinctrl-qcom-add-eliza-pinctrl-driver.patch` - 2026-02-16 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14424687/ - skip — separate Eliza SoC, in base - [v3,2/2] pinctrl: qcom: Add Eliza pinctrl driver
- `p14457415-dt-bindings-pinctrl-qcom-add-milos-lpi-pinctrl.patch` - 2026-03-06 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14457415/ - skip — present in base, handled elsewhere - [1/4] dt-bindings: pinctrl: qcom: Add Milos LPI pinctrl
- `p14457417-pinctrl-qcom-add-milos-lpass-lpi-tlmm.patch` - 2026-03-06 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14457417/ - skip — present in base, handled elsewhere - [2/4] pinctrl: qcom: Add Milos LPASS LPI TLMM
- `p14457416-arm64-defconfig-enable-milos-lpass-lpi-pinctrl-driver.patch` - 2026-03-06 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14457416/ - skip — merged upstream before base - [3/4] arm64: defconfig: Enable Milos LPASS LPI pinctrl driver
- `p14688890-dt-bindings-pinctrl-qcom-milos-lpass-lpi-pinctrl-add-eliza-pinctrl.patch` - 2026-07-15 - Ravi Hothi - https://patchwork.kernel.org/project/linux-arm-msm/patch/14688890/ - skip — merged upstream before base - [v3,1/2] dt-bindings: pinctrl: qcom,milos-lpass-lpi-pinctrl: Add Eliza pinctrl
- `p14688891-pinctrl-qcom-milos-lpass-lpi-add-eliza-lpass-lpi-tlmm.patch` - 2026-07-15 - Ravi Hothi - https://patchwork.kernel.org/project/linux-arm-msm/patch/14688891/ - skip — merged upstream before base - [v3,2/2] pinctrl: qcom: milos-lpass-lpi: Add Eliza LPASS LPI TLMM
- `p15025461-pinctrl-qcom-milos-mark-egpio-as-a-gpio-pin-function.patch` - 2026-11-26 - Bartosz Golaszewski - https://patchwork.kernel.org/project/linux-arm-msm/patch/15025461/ - backport candidate — merged after base - [v2,03/11] pinctrl: qcom: milos: mark egpio as a GPIO pin function
- `p15042374-dt-bindings-pinctrl-qcom-milos-tlmm-drop-nonexistent-gpio167-from-pins.patch` - 2026-12-01 - Bartosz Golaszewski - https://patchwork.kernel.org/project/linux-arm-msm/patch/15042374/ - backport candidate — merged after base - [1/7] dt-bindings: pinctrl: qcom,milos-tlmm: drop nonexistent gpio167 from pins

## clk

- `p14146455-dt-bindings-clock-qcom-document-the-milos-rpmh-clock-controller.patch` - 2025-07-07 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14146455/ - skip — merged upstream before base - [v2,1/4] dt-bindings: clock: qcom: Document the Milos RPMH Clock Controller
- `p14146456-clk-qcom-rpmh-add-support-for-rpmh-clocks-on-milos.patch` - 2025-07-07 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14146456/ - skip — merged upstream before base - [v2,2/4] clk: qcom: rpmh: Add support for RPMH clocks on Milos
- `p14146457-dt-bindings-clock-qcom-document-the-milos-tcsr-clock-controller.patch` - 2025-07-07 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14146457/ - skip — merged upstream before base - [v2,3/4] dt-bindings: clock: qcom: document the Milos TCSR Clock Controller
- `p14146458-clk-qcom-tcsrcc-sm8650-add-support-for-milos-soc.patch` - 2025-07-07 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14146458/ - skip — merged upstream before base - [v2,4/4] clk: qcom: tcsrcc-sm8650: Add support for Milos SoC
- `p14157148-dt-bindings-clock-qcom-document-the-milos-global-clock-controller.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157148/ - skip — merged upstream before base - [v3,02/11] dt-bindings: clock: qcom: document the Milos Global Clock Controller
- `p14157152-clk-qcom-add-global-clock-controller-gcc-driver-for-milos.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157152/ - skip — merged upstream before base - [v3,03/11] clk: qcom: Add Global Clock controller (GCC) driver for Milos
- `p14157149-dt-bindings-clock-qcom-document-the-milos-camera-clock-controller.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157149/ - skip — merged upstream before base - [v3,04/11] dt-bindings: clock: qcom: document the Milos Camera Clock Controller
- `p14157151-clk-qcom-add-camera-clock-controller-camcc-driver-for-milos.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157151/ - skip — merged upstream before base - [v3,05/11] clk: qcom: Add Camera Clock controller (CAMCC) driver for Milos
- `p14157150-dt-bindings-clock-qcom-document-the-milos-display-clock-controller.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157150/ - skip — merged upstream before base - [v3,06/11] dt-bindings: clock: qcom: document the Milos Display Clock Controller
- `p14157154-clk-qcom-add-display-clock-controller-dispcc-driver-for-milos.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157154/ - skip — merged upstream before base - [v3,07/11] clk: qcom: Add Display Clock controller (DISPCC) driver for Milos
- `p14157153-dt-bindings-clock-qcom-document-the-milos-gpu-clock-controller.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157153/ - skip — merged upstream before base - [v3,08/11] dt-bindings: clock: qcom: document the Milos GPU Clock Controller
- `p14157155-clk-qcom-add-graphics-clock-controller-gpucc-driver-for-milos.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157155/ - skip — merged upstream before base - [v3,09/11] clk: qcom: Add Graphics Clock controller (GPUCC) driver for Milos
- `p14157156-dt-bindings-clock-qcom-document-the-milos-video-clock-controller.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157156/ - skip — merged upstream before base - [v3,10/11] dt-bindings: clock: qcom: document the Milos Video Clock Controller
- `p14157157-clk-qcom-add-video-clock-controller-videocc-driver-for-milos.patch` - 2025-07-15 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14157157/ - skip — merged upstream before base - [v3,11/11] clk: qcom: Add Video Clock controller (VIDEOCC) driver for Milos
- `p14196077-clk-qcom-milos-constify-struct-qcom-cc-desc.patch` - 2025-08-20 - Krzysztof Kozlowski - https://patchwork.kernel.org/project/linux-arm-msm/patch/14196077/ - skip — merged upstream before base - clk: qcom: milos: Constify 'struct qcom_cc_desc'
- `p14332221-clk-qcom-gcc-milos-update-the-sdcc-rcgs-to-use-shared-floor-ops.patch` - 2025-11-27 - Jagadeesh Kona - https://patchwork.kernel.org/project/linux-arm-msm/patch/14332221/ - skip — merged upstream before base - [v2,5/8] clk: qcom: gcc-milos: Update the SDCC RCGs to use shared_floor_ops
- `p14452086-clk-qcom-dispcc-milos-fix-dsi-byte-clock-rate-setting.patch` - 2026-03-04 - Konrad Dybcio - https://patchwork.kernel.org/project/linux-arm-msm/patch/14452086/ - skip — merged upstream before base - [3/5] clk: qcom: dispcc-milos: Fix DSI byte clock rate setting
- `p14468653-dt-bindings-clock-qcom-document-the-eliza-global-clock-controller.patch` - 2026-03-11 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14468653/ - skip — separate Eliza SoC, in base - [RESEND,v6,1/6] dt-bindings: clock: qcom: document the Eliza Global Clock Controller
- `p14468661-clk-qcom-add-support-for-global-clock-controller-on-eliza.patch` - 2026-03-11 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14468661/ - skip — separate Eliza SoC, in base - [RESEND,v6,5/6] clk: qcom: Add support for Global clock controller on Eliza
- `p14468654-dt-bindings-clock-qcom-document-the-eliza-tcsr-clock-controller.patch` - 2026-03-11 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14468654/ - skip — separate Eliza SoC, in base - [RESEND,v6,2/6] dt-bindings: clock: qcom: Document the Eliza TCSR Clock Controller
- `p14468660-clk-qcom-add-tcsr-clock-driver-for-eliza.patch` - 2026-03-11 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14468660/ - skip — separate Eliza SoC, in base - [RESEND,v6,6/6] clk: qcom: Add TCSR clock driver for Eliza
- `p14481508-clk-qcom-milos-cleanup-redundant-header-includes.patch` - 2026-03-18 - Krzysztof Kozlowski - https://patchwork.kernel.org/project/linux-arm-msm/patch/14481508/ - skip — merged upstream before base - [4/5] clk: qcom: milos: Cleanup redundant header includes
- `p14527899-dt-bindings-clock-qcom-document-the-milos-gx-clock-controller.patch` - 2026-04-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14527899/ - skip — merged upstream before base - [v3,1/3] dt-bindings: clock: qcom: document the Milos GX clock controller
- `p14527900-clk-qcom-add-support-for-gxclk-for-milos.patch` - 2026-04-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14527900/ - skip — merged upstream before base - [v3,2/3] clk: qcom: Add support for GXCLK for Milos
- `p14734224-dt-bindings-clock-qcom-milos-camcc-add-missing-power-domains-support.patch` - 2026-08-06 - Taniya Das - https://patchwork.kernel.org/project/linux-arm-msm/patch/14734224/ - skip — merged upstream before base - [v10,01/10] dt-bindings: clock: qcom,milos-camcc: Add missing power-domains support
- `p14734225-dt-bindings-clock-qcom-milos-videocc-add-missing-power-domains-support.patch` - 2026-08-06 - Taniya Das - https://patchwork.kernel.org/project/linux-arm-msm/patch/14734225/ - skip — merged upstream before base - [v10,02/10] dt-bindings: clock: qcom,milos-videocc: Add missing power-domains support

## regulator

- `p14131705-soc-qcom-socinfo-add-pm7550-pmiv0108-pmics.patch` - 2025-06-25 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14131705/ - skip — merged upstream before base - [3/3] soc: qcom: socinfo: Add PM7550 & PMIV0108 PMICs
- `p14149501-dts-add-pmiv0104-pmic.patch` - 2025-07-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14149501/ - skip — merged as 14343754 - [v2,4/4] arm64: dts: qcom: Add PMIV0104 PMIC
- `p14149498-dt-bindings-mfd-qcom-spmi-pmic-document-pmiv0104.patch` - 2025-07-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14149498/ - skip — present in base, handled elsewhere - [v2,1/4] dt-bindings: mfd: qcom,spmi-pmic: Document PMIV0104
- `p14343752-dts-pm8550vs-disable-different-pmic-sids-by-default.patch` - 2025-12-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14343752/ - skip — merged upstream before base - [v4,5/9] arm64: dts: qcom: pm8550vs: Disable different PMIC SIDs by default
- `p14343753-dts-add-pm7550-pmic.patch` - 2025-12-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14343753/ - skip — merged upstream before base - [v4,6/9] arm64: dts: qcom: Add PM7550 PMIC
- `p14343754-dts-add-pmiv0104-pmic.patch` - 2025-12-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14343754/ - skip — merged upstream before base - [v4,7/9] arm64: dts: qcom: Add PMIV0104 PMIC

## rpmh

- `p14146468-dt-bindings-power-qcom-rpmpd-document-the-milos-rpmh-power-domains.patch` - 2025-07-07 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14146468/ - skip — present in base, handled elsewhere - [v2,1/2] dt-bindings: power: qcom,rpmpd: document the Milos RPMh Power Domains
- `p14146469-pmdomain-qcom-rpmhpd-add-milos-power-domains.patch` - 2025-07-07 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14146469/ - skip — present in base, handled elsewhere - [v2,2/2] pmdomain: qcom: rpmhpd: Add Milos power domains
- `p14149602-dt-bindings-interconnect-document-the-rpmh-network-on-chip-interconnect-in-qualc.patch` - 2025-07-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14149602/ - skip — present in base, handled elsewhere - [v3,1/2] dt-bindings: interconnect: document the RPMh Network-On-Chip Interconnect in Qualcomm Milos SoC
- `p14343750-dt-bindings-qcom-pdc-document-the-milos-power-domain-controller.patch` - 2025-12-10 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14343750/ - skip — present in base, handled elsewhere - [v4,3/9] dt-bindings: qcom,pdc: document the Milos Power Domain Controller
- `p14347056-soc-qcom-pd-mapper-add-support-for-sm7635.patch` - 2025-12-14 - Alexander Koskovich - https://patchwork.kernel.org/project/linux-arm-msm/patch/14347056/ - skip — superseded by a later revision - soc: qcom: pd-mapper: Add support for SM7635
- `p14385199-soc-qcom-pd-mapper-add-milos-compatible.patch` - 2026-01-16 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14385199/ - skip — merged upstream before base - [1/5] soc: qcom: pd-mapper: Add Milos compatible
- `p14445377-dt-bindings-power-qcom-rpmpd-document-the-eliza-rpmh-power-domains.patch` - 2026-02-24 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14445377/ - skip — separate Eliza SoC, in base - [v4,1/2] dt-bindings: power: qcom,rpmpd: document the Eliza RPMh Power Domains
- `p14445378-pmdomain-qcom-rpmhpd-add-eliza-rpmh-power-domains.patch` - 2026-02-24 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14445378/ - skip — separate Eliza SoC, in base - [v4,2/2] pmdomain: qcom: rpmhpd: Add Eliza RPMh Power Domains
- `p14468658-dt-bindings-clock-qcom-rpmhcc-add-rpmhcc-for-eliza.patch` - 2026-03-11 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14468658/ - skip — separate Eliza SoC, in base - [RESEND,v6,3/6] dt-bindings: clock: qcom-rpmhcc: Add RPMHCC for Eliza

## icc

- `p14149603-interconnect-qcom-add-milos-interconnect-provider-driver.patch` - 2025-07-09 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14149603/ - skip — present in base, handled elsewhere - [v3,2/2] interconnect: qcom: Add Milos interconnect provider driver
- `p14434344-dt-bindings-interconnect-document-the-rpmh-network-on-chip-interconnect-in-qualc.patch` - 2026-02-24 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14434344/ - skip — separate Eliza SoC, in base - [v4,1/2] dt-bindings: interconnect: document the RPMh Network-On-Chip interconnect in Qualcomm Eliza
- `p14434345-interconnect-qcom-add-eliza-interconnect-provider-driver.patch` - 2026-02-24 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14434345/ - skip — separate Eliza SoC, in base - [v4,2/2] interconnect: qcom: Add Eliza interconnect provider driver
- `p14444970-dt-bindings-interconnect-osm-l3-add-eliza-epss-l3-compatible.patch` - 2026-03-02 - Abel Vesa - https://patchwork.kernel.org/project/linux-arm-msm/patch/14444970/ - skip — separate Eliza SoC, in base - [v2] dt-bindings: interconnect: OSM L3: Add Eliza EPSS L3 compatible
- `p14693624-dt-bindings-interconnect-qcom-bwmon-add-milos-cpu-bwmon-compatible.patch` - 2026-07-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14693624/ - skip — merged upstream before base - [1/2] dt-bindings: interconnect: qcom-bwmon: Add Milos cpu-bwmon compatible
- `p14693880-dt-bindings-interconnect-osm-l3-document-milos-osm-l3-compatible.patch` - 2026-07-17 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14693880/ - skip — merged upstream before base - [v2,1/2] dt-bindings: interconnect: OSM L3: Document Milos OSM L3 compatible

## tsens

- `p14154813-dt-bindings-thermal-qcom-tsens-document-the-milos-temperature-sensor.patch` - 2025-07-13 - Luca Weiss - https://patchwork.kernel.org/project/linux-arm-msm/patch/14154813/ - skip — present in base, handled elsewhere - [v2,08/15] dt-bindings: thermal: qcom-tsens: document the Milos Temperature Sensor
- `p14499303-dt-bindings-thermal-qcom-tsens-add-eliza-soc-tsens.patch` - 2026-03-27 - Krzysztof Kozlowski - https://patchwork.kernel.org/project/linux-arm-msm/patch/14499303/ - skip — separate Eliza SoC, in base - [RESEND] dt-bindings: thermal: qcom-tsens: Add Eliza SoC TSENS

## PM8550B typec/VBUS and ADC-TM (owned here, power points at these)

Byte-identical copies existed in the power queue; power dropped its five and keeps its NOTES
lines pointing here, so these are the only copies.

- `xpower-01-pm8550b-typec-vbus-nodes.patch` - 2026-11-25 - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261125-topic-sm8650-deckard-tcpm-v1-1-4af33e89ea9e@linaro.org/ - reference — state=mainlined, DTS template for the PM8550B typec + vbus nodes - [1/3] arm64: dts: qcom: pm8550b: add USB VBUS regulator and Type-C nodes
- `xpower-02-usb-vbus-regulator-pm8550b.patch` - 2026-11-20 - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261120-topic-sm8x50-pm8550b-usb-vbus-v1-2-bbda7b708359@linaro.org/ - apply — state=mainlined, PM8550B VBUS regulator needed for OTG and role swap - [2/2] regulator: qcom_usb_vbus: add PM8550B support
- `xpower-03-typec-bindings-wakeup-source.patch` - 2026-12-28 - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-add_wakeup_support_pmic_typec-v1-1-620b971aa401@oss.qualcomm.com/ - reference — state=new, competing series with 15129796, bindings text only - [1/3] dt-bindings: usb: qcom,pmic-typec: document wakeup-source property
- `xpower-04-pm8550-bcl-sensor-node.patch` - 2026-11-23 - https://patchwork.kernel.org/project/linux-arm-msm/patch/20261124-qcom-bcl-hwmon-v5-8-747d5383d538@oss.qualcomm.com/ - reference — state=changes-requested, enables the PM8550 BCL current-limit sensor - [v5,08/12] arm64: dts: qcom: pm8550: Enable BCL sensor node
- `xpower-05-adc-tm5-gen3-bindings.patch` - 2026-05-26 - https://patchwork.kernel.org/project/linux-pm/patch/20260526-gen3_adc_tm-v2-2-702fbac919ac@oss.qualcomm.com/ - reference — state=new, DTS peer needs the compatible - [v2,2/2] thermal: qcom: add support for PMIC5 Gen3 ADC thermal monitoring
