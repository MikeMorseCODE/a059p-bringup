# A059P upstream power-management patches

Collected 2026-12-28. Nothing here is applied; each file is the raw patch as mailed,
fetched from patchwork.kernel.org. Verdicts: `apply` worth carrying now, `hold` needs
review or depends on a series, `reference` bindings/companion only, `skip` a different
charger or PMIC family. `state` is patchwork's state at collection time. Baseline is
milos-7.2.y ae506b2c9129; anything marked mainlined is not in that base.

## Charger and USB-PD controller

- `pd-charger/20260714-01-typec-uninit-debug-vals.patch` — 2026-07-14 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260714163913.151008-1-kovalev@altlinux.org/ — apply — state=handled-elsewhere — [v2] usb: typec: qcom-pmic-typec: avoid uninit values in dev_dbg() error paths
  v2, merged 2026-07-14, not in our base. Uninitialised values in dev_dbg() error paths.
- `pd-charger/20260820-02-typec-disable-cc-debounce-on-stop.patch` — 2026-08-20 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260820135307.153773-2-fanwu01@zju.edu.cn/ — apply — state=mainlined — [v2,1/2] usb: typec: qcom-pmic-typec: disable cc_debounce_dwork on stop
  Merged 2026-08-20, not in our base. Companion of 14759305 (drain on port_start failure).
- `pd-charger/20261201-03-typec-pdphy-disable-on-stop.patch` — 2026-12-01 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261201-topic-tcpm-qcom-fixes-v3-1-8dca0188915e@linaro.org/ — apply — state=handled-elsewhere — [v3,1/3] usb: typec: qcom-pmic-typec: pdphy: disable the PD PHY on stop
  v3. PD PHY left running after port stop, wasting power and holding resources.
- `pd-charger/20261201-04-typec-detach-port-on-probe.patch` — 2026-12-01 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261201-topic-tcpm-qcom-fixes-v3-2-8dca0188915e@linaro.org/ — apply — state=handled-elsewhere — [v3,2/3] usb: typec: qcom-pmic-typec: detach the port on probe
  v3. Port state after reboot can claim sink while nothing is attached.
- `pd-charger/20261201-05-typec-detach-port-on-shutdown.patch` — 2026-12-01 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261201-topic-tcpm-qcom-fixes-v3-3-8dca0188915e@linaro.org/ — apply — state=handled-elsewhere — [v3,3/3] usb: typec: qcom-pmic-typec: detach the port on shutdown
  v3. Leaves the port in a sane state for the next bootloader/kernel.
- `pd-charger/20261228-06-typec-wait-cc-debounce-in-get-cc.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.30213-2-vladislav.poplavskiy2004@gmail.com/ — hold — state=new — [v3,1/2] usb: typec: qcom-pmic-typec: wait for CC debounce in get_cc()
  v3. Pairs with 15129791. Keeps get_cc() honest while debounce is pending; A059P PD attach can be classed before tCCdebounce.
- `pd-charger/20261228-07-typec-drop-software-cc-debounce.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.30213-3-vladislav.poplavskiy2004@gmail.com/ — hold — state=new — [v3,2/2] usb: typec: qcom-pmic-typec: drop the software CC debounce
  v3. Drops the software CC debounce in favour of hardware debounce; supersedes the v2 approach used on phones with slow PD PHY.
- `pd-charger/20261228-08-typec-keep-sink-attached-across-hard-reset.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.50421-2-vladislav.poplavskiy2004@gmail.com/ — apply — state=new — [v5,1/5] usb: typec: qcom-pmic-typec: keep the sink attached during Hard Reset
  v5. Without this a PD Hard Reset looks like a detach and TC state machine bounces. Applies cleanly to qcom_pmic_typec_port.c.
- `pd-charger/20261228-09-typec-pdphy-hard-reset-frame-type.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.50421-3-vladislav.poplavskiy2004@gmail.com/ — apply — state=new — [v5,2/5] usb: typec: qcom-pmic-typec: pdphy: fix the Hard Reset frame type
  v5. Fixes wrong PD frame type on Hard Reset; mandatory for spec-compliant PD partners.
- `pd-charger/20261228-10-typec-start-pdphy-before-port.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.50421-4-vladislav.poplavskiy2004@gmail.com/ — apply — state=new — [v5,3/5] usb: typec: qcom-pmic-typec: start the PD PHY before the port
  v5. PD PHY must be powered before the port starts; ordering fix.
- `pd-charger/20261228-11-typec-pdphy-power-off-with-rx.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.50421-5-vladislav.poplavskiy2004@gmail.com/ — apply — state=new — [v5,4/5] usb: typec: qcom-pmic-typec: pdphy: turn the PHY off with RX
  v5. Turns the PD PHY off together with RX; cuts idle drain while still attached.
- `pd-charger/20261228-12-typec-wakeup-on-attach-detach.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228084245.50421-6-vladislav.poplavskiy2004@gmail.com/ — apply — state=new — [v5,5/5] usb: typec: qcom-pmic-typec: support wakeup on attach and detach
  v5. Wakeup source so plugging a charger wakes the phone. Needs DTS wakeup-source on the typec node.
- `pd-charger/20261228-13-typec-bindings-wakeup-source.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-add_wakeup_support_pmic_typec-v1-1-620b971aa401@oss.qualcomm.com/ — reference — state=new — [1/3] dt-bindings: usb: qcom,pmic-typec: document wakeup-source property
  Competing series with 15129796 (Rakesh Kota). Bindings text only, do not take both series.
- `pd-charger/20261228-13-typec-wake-usb-events-alt.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-add_wakeup_support_pmic_typec-v1-2-620b971aa401@oss.qualcomm.com/ — hold — state=new — [2/3] usb: typec: qcom-pmic-typec: support waking system from USB events
  Alternative wakeup implementation to 15129796; pick one series.

## Fuel gauge and charger (qcom_battmgr)

- `fuel-gauge/20260609-01-battmgr-thermal-mitigation.patch` — 2026-06-09 — https://patchwork.kernel.org/project/linux-pm/patch/20260609-cooling_device_reg-v1-2-e15bddcb0086@qti.qualcomm.com/ — hold — state=handled-elsewhere — [2/2] power: supply: qcom_battmgr: Add thermal mitigation support
  Battery thermal mitigation via PMIC GLINK; changes-requested upstream.
- `fuel-gauge/20260727-02-battmgr-terminate-fw-strings.patch` — 2026-07-27 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260727074119.2585463-1-sammiee5311@gmail.com/ — apply — state=mainlined — power: supply: qcom_battmgr: terminate the strings from firmware
  Merged 2026-07-27. Firmware model/manufacturer strings are not NUL-terminated.
- `fuel-gauge/20260731-03-battmgr-uaf-on-remove.patch` — 2026-07-31 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260731022006.317192-1-fanwu01@zju.edu.cn/ — apply — state=mainlined — power: supply: qcom_battmgr: fix use-after-free of battmgr on remove
  Merged 2026-07-31, not in our base. Use-after-free of battmgr on remove.
- `fuel-gauge/20260806-04-battmgr-multi-port-usbc.patch` — 2026-08-06 — https://patchwork.kernel.org/project/linux-pm/patch/20260806-b4-battmgr-multiport-usb-v2-1-1a6dd1e06cc2@oss.qualcomm.com/ — hold — state=handled-elsewhere — [v2] power: supply: qcom_battmgr: Add multi-port USB-C power supply support
  v2. Multi USB-C port support; A059P is single port, take only if the series settles.
- `fuel-gauge/20261007-05-battmgr-usb-input-current-limit.patch` — 2026-10-07 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261007123939.1679-1-26rote@gmail.com/ — apply — state=mainlined — power: supply: qcom_battmgr: Allow setting the USB input current limit
  Merged 2026-10-07, not in our base. Lets userspace cap input current; A059P charges at full rate otherwise.
- `fuel-gauge/20261008-06-battmgr-report-full-batteries.patch` — 2026-10-08 — https://patchwork.kernel.org/project/linux-pm/patch/20261008-battmgr-full-v1-1-4f5485a9c421@oss.qualcomm.com/ — apply — state=handled-elsewhere — power: supply: qcom_battmgr: report full batteries
  Merged 2026-10-08, not in our base. Without it a full battery never reports FULL to userspace.
- `fuel-gauge/20261012-07-battmgr-usb-adap-type.patch` — 2026-10-12 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261012130053.442-1-26rote@gmail.com/ — apply — state=mainlined — [v2] power: supply: qcom_battmgr: report the USB type from USB_ADAP_TYPE
  v2, merged 2026-10-12, not in our base. Report the real USB adapter type instead of guessing.
- `fuel-gauge/20261013-08-battmgr-notify-supplies-online.patch` — 2026-10-13 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261013-upstream-battmgr-charger-online-v1-1-731973e133a0@gmail.com/ — apply — state=mainlined — power: supply: qcom_battmgr: Notify charger supplies of online changes
  Merged 2026-10-13, not in our base. Charger supplies must emit power_supply_changed on online transitions.
- `fuel-gauge/20261020-09-battmgr-connector-temperature.patch` — 2026-10-20 — https://patchwork.kernel.org/project/linux-pm/patch/20261020-topic-usb_temp-v1-1-3dbe390f9834@oss.qualcomm.com/ — apply — state=handled-elsewhere — power: supply: qcom_battmgr: Expose USB connector temperature
  Merged 2026-10-20, not in our base. Exposes USB connector temperature, needed for charge throttling.
- `fuel-gauge/20261102-10-battmgr-uaf-pmic-glink-unbind.patch` — 2026-11-02 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261102-battmgr-client-teardown-uaf-v1-1-972fc5a5e0c9@oss.qualcomm.com/ — apply — state=mainlined — power: supply: qcom_battmgr: Fix pmic_glink client use-after-free on unbind
  Merged 2026-11-02, not in our base. Client use-after-free on pmic_glink unbind.
- `fuel-gauge/20261112-11-battmgr-expose-charge-current-limit.patch` — 2026-11-12 — https://patchwork.kernel.org/project/linux-pm/patch/20261112134927.95-3-26rote@gmail.com/ — hold — state=handled-elsewhere — [v2,2/2] power: supply: qcom_battmgr: expose the charge current limit
  v2. Exposes CHARGE_CURRENT_MAX; useful for thermal daemon once 14985907 lands.
- `fuel-gauge/20261112-12-battmgr-battery-current-sign.patch` — 2026-11-12 — https://patchwork.kernel.org/project/linux-pm/patch/20261112134927.95-2-26rote@gmail.com/ — hold — state=handled-elsewhere — [v2,1/2] power: supply: qcom_battmgr: fix the battery current sign on Kaanapali
  v2. Negative current sign on Kaanapali-class firmware, check whether SM7635 firmware shares it.
- `fuel-gauge/20261115-13-battmgr-early-usb-input-limit.patch` — 2026-11-15 — https://patchwork.kernel.org/project/linux-pm/patch/20261116-vantage-battmgr-v1-1-7b59157377b7@yahoo.com/ — hold — state=handled-elsewhere — [1/2] power: supply: qcom_battmgr: Apply a USB input current limit set early
  v2. Early limit before the first battery status arrives; flash-of-full-current problem.
- `fuel-gauge/20261115-14-battmgr-dont-limit-charger-input.patch` — 2026-11-15 — https://patchwork.kernel.org/project/linux-pm/patch/20261116-vantage-battmgr-v1-2-7b59157377b7@yahoo.com/ — hold — state=handled-elsewhere — [2/2] power: supply: qcom_battmgr: Don't limit the input current of chargers
  v2. Companion of 14985907: do not clamp dedicated chargers to USB limits.
- `fuel-gauge/20261118-15-battmgr-negative-temperature.patch` — 2026-11-18 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261119-upstream-qcom-battmgr-fixes-v1-v1-3-ca83700c08c1@gmail.com/ — apply — state=mainlined — [3/3] power: supply: qcom_battmgr: fix negative temperature values
  Merged 2026-11-18. Temperature below 0 C is reported as huge positive.
- `fuel-gauge/20261118-16-battmgr-ack-payload-errors.patch` — 2026-11-18 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261119-upstream-qcom-battmgr-fixes-v1-v1-2-ca83700c08c1@gmail.com/ — apply — state=mainlined — [2/3] power: supply: qcom_battmgr: complete ack on callback payload errors
  Merged 2026-11-18. Missing ack on payload errors stalls the next request.
- `fuel-gauge/20261120-17-battmgr-stop-faking-presence.patch` — 2026-11-20 — https://patchwork.kernel.org/project/linux-pm/patch/20261121-batt-pres-fix-v1-1-2e8b2cc98a1e@oss.qualcomm.com/ — hold — state=handled-elsewhere — power: supply: qcom_battmgr: stop faking battery presence on Glymur & X1E80100
  Glymur/X1E only. Reference for SM7635 shape.
- `fuel-gauge/20261201-18-battmgr-gate-on-interfaces.patch` — 2026-12-01 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261201-add_dc_in_support-v2-2-ce0714828365@oss.qualcomm.com/ — hold — state=handled-elsewhere — [v2,2/3] power: supply: qcom_battmgr: Gate power supplies on battmgr-interfaces
  v2. Only register supplies the firmware advertises; phones are unaffected but it guards partial firmware.
- `fuel-gauge/20261202-19-battmgr-start-threshold-zero.patch` — 2026-12-02 — https://patchwork.kernel.org/project/linux-pm/patch/20261202122952.592981-1-turbine.bmw@gmail.com/ — hold — state=handled-elsewhere — [v2] power: supply: qcom_battmgr: treat a start threshold of 0 as none
  v2. A start threshold of 0 means disabled, not 0 %.
- `fuel-gauge/20261203-20-battmgr-lock-in-enable-worker.patch` — 2026-12-03 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261203161316.319090-10-lee@kernel.org/ — apply — state=mainlined — [09/10] power: supply: qcom_battmgr: Hold battmgr->lock in qcom_battmgr_enable_worker()
  Merged 2026-12-03. enable_work races the status path without the lock.
- `fuel-gauge/20261220-21-battmgr-charge-capacity-sm8350-sm8550.patch` — 2026-12-20 — https://patchwork.kernel.org/project/linux-pm/patch/20261220-fix-battmgr-units-v1-1-91214a32205f@gmail.com/ — apply — state=new — power: supply: qcom_battmgr: Report charge capacity on SM8350 and SM8550
  SM7635-class firmware (SM8350/SM8550 protocol) already reports CHARGE_NOW; our variant masks it out.
- `fuel-gauge/20261223-22-battmgr-oplus-otg-vbus-quirk.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/179801817593.382350.12904699340527986988@gmail.com/ — hold — state=new — [v5,2/2] power: supply: qcom_battmgr: add OPLUS OTG VBUS quirk
  v5 body; the v2 mail was line-wrapped and truncated mid-hunk, so the file carries v5.
  OPLUS/Nothing-family firmware keeps VBUS on OTG; matches a Nothing phone quirk shape. Verify on A059P first.
- `fuel-gauge/20261224-23-battmgr-reject-overflowing-capacity.patch` — 2026-12-24 — https://patchwork.kernel.org/project/linux-pm/patch/20261224234543.2358139-1-shawnq1@163.com/ — apply — state=new — power: supply: qcom_battmgr: reject overflowing capacity
  Firmware can report capacity that overflows after *1000; battery percentage wraps to nonsense.
- `fuel-gauge/20261225-24-smbx-dcin-input-config.patch` — 2026-12-25 — https://patchwork.kernel.org/project/linux-pm/patch/20261225-smbx-dcin-v2-3-fc07f2c9d1ab@ixit.cz/ — skip — state=new — [v2,3/4] power: supply: qcom_smbx: Configure the DCIN input
  PMI8998 SMBx family, not battmgr.
- `fuel-gauge/20261226-25-smbx-sm1351-charger-driver.patch` — 2026-12-26 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261226123826.63923-3-thenguyen1024@gmail.com/ — skip — state=handled-elsewhere — [v4,2/2] power: supply: Add Qualcomm SMB1351 charger driver
  SMB1351 is a separate I2C charger, A059P charges through PM8550BH + battmgr.

## Battery thermal (adc-tm5, temp-alarm)

- `battery-thermal/20260526-01-adc-tm5-gen3-bindings.patch` — 2026-05-26 — https://patchwork.kernel.org/project/linux-pm/patch/20260526-gen3_adc_tm-v2-2-702fbac919ac@oss.qualcomm.com/ — reference — state=new — [v2,2/2] thermal: qcom: add support for PMIC5 Gen3 ADC thermal monitoring
  v2 bindings, merged with 14703086; DTS peer needs the compatible.
- `battery-thermal/20260722-01-adc-tm5-gen3-pmic5-gen3-support.patch` — 2026-07-22 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260722-gen3_adc_tm-v4-3-011981f756c8@oss.qualcomm.com/ — apply — state=mainlined — [v4,3/3] thermal: qcom: add support for PMIC5 Gen3 ADC thermal monitoring
  v4, merged 2026-07-22, not in our base. Our PM8550BH is PMIC5 Gen3 ADC; ohne this no battery thermals.
- `battery-thermal/20260724-02-adc-tm5-drop-ii-val-int.patch` — 2026-07-24 — https://patchwork.kernel.org/project/linux-pm/patch/20260724-adc-tm5-drop-iio-val-int-check-v1-1-0b85a0895dd7@oss.qualcomm.com/ — apply — state=new — thermal: qcom-spmi-adc-tm5: drop IIO_VAL_INT check in adc_tm5_get_temp
  Merged 2026-07-24. Bad IIO_VAL_INT check in adc_tm5_get_temp.
- `battery-thermal/20260731-03-adc-tm5-gen3-pmic5-gen4.patch` — 2026-07-31 — https://patchwork.kernel.org/project/linux-pm/patch/20260731-pmic5_gen4_adc-v1-3-9c49b2eea6f9@oss.qualcomm.com/ — hold — state=handled-elsewhere — [3/7] thermal: qcom: qcom-spmi-adc-tm5-gen3: Add support for QCOM PMIC5 Gen4 ADC
  Gen4 ADC support; take only for documentation of the gen split.
- `battery-thermal/20260808-04-adc-tm5-einval-temp-reads.patch` — 2026-08-08 — https://patchwork.kernel.org/project/linux-pm/patch/20260808023938.57146-1-phollinsky@holtechnik.com/ — apply — state=new — thermal: qcom-spmi-adc-tm5: fix all temperature reads failing with -EINVAL
  All temperature reads fail with -EINVAL on current code paths.
- `battery-thermal/20260928-05-temp-alarm-temp-map-index.patch` — 2026-09-28 — https://patchwork.kernel.org/project/linux-pm/patch/20260928132823.1426513-1-djakov@kernel.org/ — apply — state=new — thermal/drivers/qcom-spmi-temp-alarm: Fix temp_map indexing
  Merged 2026-09-28, not in our base. Out-of-bounds temp_map indexing.
- `battery-thermal/20261123-07-pm8550-bcl-sensor-node.patch` — 2026-11-23 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261124-qcom-bcl-hwmon-v5-8-747d5383d538@oss.qualcomm.com/ — reference — state=changes-requested — [v5,08/12] arm64: dts: qcom: pm8550: Enable BCL sensor node
  v5. Enables the PM8550 BCL current-limit sensor; DTS-side, hand to the SoC-DTS peer.
- `battery-thermal/20261124-06-adc-tm5-gen3-threaded-irq.patch` — 2026-11-24 — https://patchwork.kernel.org/project/linux-pm/patch/20261124-adctm5_gen3_hardirq_removal-v3-1-c7923e9a54c1@oss.qualcomm.com/ — hold — state=new — [v3] thermal: qcom-spmi-adc-tm5-gen3: move hardirq actions into threaded handler
  v3. Moves hardirq actions to a threaded handler; long SPMI reads in hardirq.

## PMIC and SPMI

- `pmic-spmi/20260615-01-pmic5-gen3-channel-macros.patch` — 2026-06-15 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260615-topic-sm8x50-adc5-gen3-v3-1-216a2b5ccb85@linaro.org/ — reference — state=superseded — [RFC,v3,1/6] arm64: dts: qcom: add PMIC5 Gen3 macros for channel numbers
  RFC v3. PMIC5 Gen3 ADC channel macros; DTS peer needs these for thermal channels.
- `pmic-spmi/20260722-02-spmi-pmic-arb-irq-trigger-shikra.patch` — 2026-07-22 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20260722-fix_shikra_spmi_interrupt_trigger_type-v1-1-1f8a13528cd7@oss.qualcomm.com/ — reference — state=mainlined — arm64: dts: qcom: Update spmi-pmic-arb interrupt trigger for shikra
  Merged 2026-07-22. Shikra trigger fix; check whether Milos needs the same.
- `pmic-spmi/20261120-03-usb-vbus-regulator-pm8550b.patch` — 2026-11-20 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261120-topic-sm8x50-pm8550b-usb-vbus-v1-2-bbda7b708359@linaro.org/ — apply — state=mainlined — [2/2] regulator: qcom_usb_vbus: add PM8550B support
  Merged 2026-11-20. PM8550B VBUS regulator, required for OTG and charger role swap.
- `pmic-spmi/20261125-04-pm8550b-typec-vbus-nodes.patch` — 2026-11-25 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261125-topic-sm8650-deckard-tcpm-v1-1-4af33e89ea9e@linaro.org/ — reference — state=mainlined — [1/3] arm64: dts: qcom: pm8550b: add USB VBUS regulator and Type-C nodes
  Merged 2026-11-25. DTS template for PM8550B typec + vbus; hand to the DTS peer.
- `pmic-spmi/20261227-03-spmi-bindings-multi-userid.patch` — 2026-12-27 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261227-b4-spmi-pmic-flat-v1-1-b3488aad9392@oss.qualcomm.com/ — reference — state=new — [RFC,01/48] dt-bindings: spmi: Allow several user IDs per device
  RFC 1/48. Several USIDs per SPMI device, precondition for the PMIC-function rework.
- `pmic-spmi/20261227-04-mfd-spmi-pmic-single-device.patch` — 2026-12-27 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261227-b4-spmi-pmic-flat-v1-3-b3488aad9392@oss.qualcomm.com/ — reference — state=new — [RFC,03/48] dt-bindings: mfd: qcom,spmi-pmic: Describe PMICs as single devices
  RFC 3/48. PMIC described as one device instead of per-function nodes.
- `pmic-spmi/20261227-05-spmi-pmic-function-base-helper.patch` — 2026-12-27 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261227-b4-spmi-pmic-flat-v1-8-b3488aad9392@oss.qualcomm.com/ — reference — state=new — [RFC,08/48] soc: qcom: spmi-pmic: Add a helper to get the base of a function
  RFC 8/48. Helper to resolve a function base address.
- `pmic-spmi/20261227-06-mfd-pmic-single-node-support.patch` — 2026-12-27 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261227-b4-spmi-pmic-flat-v1-31-b3488aad9392@oss.qualcomm.com/ — reference — state=new — [RFC,31/48] mfd: qcom-spmi-pmic: Support PMICs described by a single device node
  RFC 31/48. Core implementation of the single-node PMIC model.
- `pmic-spmi/20261228-07-spmi-mpp-irqspec-translation.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-1-6892b3a73c69@linaro.org/ — apply — state=new — [1/9] pinctrl: qcom: spmi-mpp: Correct parent irqspec translation
  1/9. Parent irqspec translation is wrong for every MPP.
- `pmic-spmi/20261228-08-spmi-mpp-exclusive-direction.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-2-6892b3a73c69@linaro.org/ — apply — state=new — [2/9] pinctrl: qcom: spmi-mpp: Make direction changes exclusive
  2/9. Direction changes must be exclusive.
- `pmic-spmi/20261228-09-spmi-mpp-pull-up-values.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-3-6892b3a73c69@linaro.org/ — apply — state=new — [3/9] pinctrl: qcom: spmi-mpp: Fix pull-up register values
  3/9. Pull-up register values written to the wrong bits.
- `pmic-spmi/20261228-10-spmi-mpp-cache-only-after-apply.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-4-6892b3a73c69@linaro.org/ — apply — state=new — [4/9] pinctrl: qcom: spmi-mpp: Don't cache new config until it is applied
  4/9. Config cached before it is applied; failed writes leave stale state.
- `pmic-spmi/20261228-11-spmi-mpp-drive-strength-encoding.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-5-6892b3a73c69@linaro.org/ — apply — state=new — [5/9] pinctrl: qcom: spmi-mpp: Fix current sink drive strength encoding
  5/9. Current-sink drive strength encoding is wrong.
- `pmic-spmi/20261228-12-spmi-mpp-dtest-decoding.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-6-6892b3a73c69@linaro.org/ — apply — state=new — [6/9] pinctrl: qcom: spmi-mpp: Fix DTEST selector decoding and validation
  6/9. DTEST selector decoding and validation.
- `pmic-spmi/20261228-13-spmi-mpp-abus4-amux.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-7-6892b3a73c69@linaro.org/ — apply — state=new — [7/9] pinctrl: qcom: spmi-mpp: Allow ABUS4 as AMUX route
  7/9. Allow ABUS4 as AMUX route.
- `pmic-spmi/20261228-14-spmi-mpp-drive-strength-binding.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-8-6892b3a73c69@linaro.org/ — apply — state=new — [8/9] dt-bindings: pinctrl: qcom,pmic-mpp: Add drive-strength
  8/9. Bindings for drive-strength, needed by 5/9.
- `pmic-spmi/20261228-15-spmi-mpp-gpio-range-twice.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-spmi-mpp-fixes-v1-9-6892b3a73c69@linaro.org/ — apply — state=new — [9/9] pinctrl: qcom: spmi-mpp: Don't add the GPIO pin range twice
  9/9. GPIO pin range added twice, breaks pinctrl consumers.

## Suspend and runtime PM

- `suspend-pm/20261222-01-pmic-glink-camano-compatible.patch` — 2026-12-22 — https://patchwork.kernel.org/project/linux-pm/patch/20261222-sm7550-soc-id-v1-v4-12-69333fbc3230@inferno0230.in/ — reference — state=new — [v4,12/21] dt-bindings: soc: qcom: qcom,pmic-glink: document Camano compatible
  v4 12/21. Camano SoC compatible; reference for the compatible naming scheme.
- `suspend-pm/20261223-02-pmic-glink-freezable-workqueue.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/f858301c7c31644b9a5da7bf21afd5d997beb38b.1798025833.git.tvlad744@gmail.com/ — apply — state=new — [v4,4/7] soc: qcom: pmic_glink: Deliver notifications from a freezable workqueue
  v4 4/7. Notifications must come from a freezable workqueue or they race suspend.
- `suspend-pm/20261223-03-pmic-glink-report-wakeup.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/ba269cfb3839e737218a62404e0c057ea3ff4004.1798025834.git.tvlad744@gmail.com/ — apply — state=new — [v4,5/7] soc: qcom: pmic_glink: Report wakeup events on behalf of clients
  v4 5/7. pmic_glink reports wakeup events for clients instead of each client inventing it.
- `suspend-pm/20261223-04-battmgr-charger-wakeup.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/1c7ad1897fab65e1384f69add1b520d835a3c8f5.1798025834.git.tvlad744@gmail.com/ — apply — state=new — [v4,7/7] power: supply: qcom_battmgr: Allow charger changes to wake up the system
  v4 7/7. Charger plug/unplug wakes the system; pairs with the typec wakeup patches.
- `suspend-pm/20261223-05-ucsi-glink-wakeup-on-connector.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/687015eade2218a5635482cb0a086162022b1e76.1798025834.git.tvlad744@gmail.com/ — apply — state=new — [v4,6/7] usb: typec: ucsi: glink: Wake up the system on connector changes
  v4 6/7. Wake on connector change through UCSI glink.
- `suspend-pm/20261223-06-ucsi-glink-remote-restart-race.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/2bda33da3cbcb4e0a0452027c801bf1cf661b795.1798025833.git.tvlad744@gmail.com/ — apply — state=new — [v4,3/7] usb: typec: ucsi: glink: Handle a restart of the remote before the work runs
  v4 3/7. Remote restart before the work runs leaves stale state.
- `suspend-pm/20261223-07-ucsi-disable-notifications-on-unregister.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/e3e6175614d3b51ae83f81de942a016692b6fc32.1798025833.git.tvlad744@gmail.com/ — apply — state=new — [v4,2/7] usb: typec: ucsi: Disable notifications after unregistering the connectors
  v4 2/7. Notifications after unregister touch freed memory.
- `suspend-pm/20261223-08-ucsi-clear-state-on-unregister.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/a4d060a57849c9830981217edbd5e6ec203a349e.1798025833.git.tvlad744@gmail.com/ — apply — state=new — [v4,1/7] usb: typec: ucsi: Clear the connector state on unregister
  v4 1/7. Connector state survives unregister.
- `suspend-pm/20261223-09-ucsi-connector-work-during-suspend.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/5a0e4c2573230ff1a10f40e195d8f957bfc022ee.1798025836.git.tvlad744@gmail.com/ — apply — state=new — [2/2] usb: typec: ucsi: Do not run connector work during system suspend
  Do not run connector work while suspended.
- `suspend-pm/20261223-10-ucsi-free-cancelled-partner-tasks.patch` — 2026-12-23 — https://patchwork.kernel.org/project/linux-pm/patch/fcab8cb90c8a6213339f1dcd52bb81e2eb134f73.1798025836.git.tvlad744@gmail.com/ — apply — state=new — [1/2] usb: typec: ucsi: Free the canceled partner tasks on unregister
  Canceled partner tasks leak on unregister.
- `suspend-pm/20261224-11-pmic-glink-altmode-port-state-sync.patch` — 2026-12-24 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261224234720.26254-1-lnicoara@thinkoid.org/ — apply — state=new — soc: qcom: pmic_glink_altmode: synchronize port state between notify and worker
  Altmode notify and worker disagree on port state; can leave a port half-configured.
- `suspend-pm/20261225-12-pmic-glink-gio-framework.patch` — 2026-12-25 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261225-gio-framework-rtc-driver-2026-10-12-v7-1-732b31944ba9@oss.qualcomm.com/ — hold — state=new — [v7,1/4] soc: qcom: Add pmic-gio GIO framework driver
  v7 series. Separate GIO PMIC GLINK instance, mostly for USB-C GIO retimers.
- `suspend-pm/20261225-13-pmic-glink-gio-instance.patch` — 2026-12-25 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261225-gio-framework-rtc-driver-2026-10-12-v7-2-732b31944ba9@oss.qualcomm.com/ — hold — state=new — [v7,2/4] soc: qcom: pmic_glink: Add GIO pmic_glink instance
  v7 2/4, companion of 15125878.
- `suspend-pm/20261225-14-pmic-glink-gio-rtc-consumer.patch` — 2026-12-25 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261225-gio-framework-rtc-driver-2026-10-12-v7-4-732b31944ba9@oss.qualcomm.com/ — hold — state=new — [v7,4/4] soc: qcom: pmic_glink_gio: Create RTC consumer once the service is up
  v7 4/4, companion of 15125878.
- `suspend-pm/20261226-15-pmic-glink-drop-altmode-driver.patch` — 2026-12-26 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261226-ucsi-glink-altmode-v2-35-1f61ceb72f8f@oss.qualcomm.com/ — reference — state=new — [v2,35/35] soc: qcom: pmic-glink: drop separate altmode driver support
  v2 35/35. Large UCSI/altmode rework; only relevant once its earlier parts land.

## Gaps that look unfixed upstream (2026-12-28)

- `arch/arm64/boot/dts/qcom/milos-nothing-asteroids.dts`: the PM8550B node carries
  regulators only. No typec, `usb-vbus`, ADC or BCL children, no battery/connector
  thermal zones, no wakeup-source.
- `qcom_battmgr` has no Milos variant; the A059P DTS uses the `sm8550-pmic-glink`
  fallback, which the driver maps to `QCOM_BATTMGR_SM8350`. Charge caps, current sign
  and `power_now` semantics for PM8550BH firmware are therefore unvalidated.
- `qcom-pmic-typec` has no runtime PM at all. Only system-sleep hooks exist, and only
  in the pending v5/v3 series collected above.
- No battery profile or charger tuning for the A059P pack (charge current, float
  voltage, JEITA steps) is upstream; battmgr exposes only what firmware reports.
- No A059P or Nothing compatible in `qcom_battmgr`/`pmic_glink` variants. The OPLUS
  OTG quirk is the closest thing and is OnePlus-only.
- No Milos SPMI/PMIC arb DTS. The spmi-mpp fixes here are driver-wide; nothing
  documents which MPPs a Nothing board uses.
- Fuel gauge and charger depend entirely on ADSP firmware over PMIC GLINK. There is no
  fallback path, so a missing or crashed ADSP firmware means no battery at all.

## Kept under soc-dts, not duplicated here

These five are byte-identical to files queued as `docs/upstream/incoming/soc-dts/xpower-*`;
- `soc-dts/xpower-01-pm8550b-typec-vbus-nodes.patch` — 2026-11-25 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261125-topic-sm8650-deckard-tcpm-v1-1-4af33e89ea9e@linaro.org/ — reference — state=mainlined — [1/3] arm64: dts: qcom: pm8550b: add USB VBUS regulator and Type-C nodes
  Merged 2026-11-25. DTS template for PM8550B typec + vbus; hand to the DTS peer.

- `soc-dts/xpower-02-usb-vbus-regulator-pm8550b.patch` — 2026-11-20 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261120-topic-sm8x50-pm8550b-usb-vbus-v1-2-bbda7b708359@linaro.org/ — apply — state=mainlined — [2/2] regulator: qcom_usb_vbus: add PM8550B support
  Merged 2026-11-20. PM8550B VBUS regulator, required for OTG and charger role swap.
- `soc-dts/xpower-03-typec-bindings-wakeup-source.patch` — 2026-12-28 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261228-add_wakeup_support_pmic_typec-v1-1-620b971aa401@oss.qualcomm.com/ — reference — state=new — [1/3] dt-bindings: usb: qcom,pmic-typec: document wakeup-source property
  Competing series with 15129796 (Rakesh Kota). Bindings text only, do not take both series.
- `soc-dts/xpower-04-pm8550-bcl-sensor-node.patch` — 2026-11-23 — https://patchwork.kernel.org/project/linux-arm-msm/patch/20261124-qcom-bcl-hwmon-v5-8-747d5383d538@oss.qualcomm.com/ — reference — state=changes-requested — [v5,08/12] arm64: dts: qcom: pm8550: Enable BCL sensor node
  v5. Enables the PM8550 BCL current-limit sensor; DTS-side, hand to the SoC-DTS peer.
- `soc-dts/xpower-05-adc-tm5-gen3-bindings.patch` — 2026-05-26 — https://patchwork.kernel.org/project/linux-pm/patch/20260526-gen3_adc_tm-v2-2-702fbac919ac@oss.qualcomm.com/ — reference — state=new — [v2,2/2] thermal: qcom: add support for PMIC5 Gen3 ADC thermal monitoring
  v2 bindings, merged with 14703086; DTS peer needs the compatible.
