# UFS bring-up notes

Status: **nodes exist in `milos-7.3.y`; the board override is the missing piece.**
The old `0001-...enable-ufs.patch` only added four supplies and omitted the
downstream rails and current limits. It has been rewritten.

## Hardware description from the stock DT

Captured from the running stock device, not inferred.

- Host: `soc/ufshc@1d84000`, 2 lanes, `iommus = <&apps_smmu 0x60 0>`, ICE present
  as `ufs_ice` and `ufs_ice_hwkm` register windows inside the host mapping.
- PHY: `soc/ufsphy_mem@1d80000`, compatible `qcom,ufs-phy-qmp-v4-crow`.
- Boot device: `ro.boot.boot_devices=soc/1d84000.ufshc`.

Stock supplies (phandle values resolved against the downstream DTS):

| Property | Rail | Downstream value |
|---|---|---|
| `vcc-supply` | L12B | max 800 mA |
| `vccq-supply` | L5F | max 750 mA (`0xb71b0`) |
| `vccq2-supply` | L4F | max 750 mA (`0xb71b0`) |
| `vdd-hba-supply` | UFS HC GDSC | — |
| `qcom,vddp-ref-clk-supply` | L5B | 100 uA |
| `qcom,vccq-parent-supply` | S2B | 210 mA |
| phy `vdda-phy-supply` / `vdda-qref-supply` | L2B | 140120 uA / 2310 uA |
| phy `vdda-pll-supply` | L4B | 18340 uA |
| phy `vdd-phy-gdsc-supply` | UFS PHY GDSC | — |

The mainline PHY driver only models `vdda-phy` and `vdda-pll`; `vdda-qref` is
left implicit (assumed always-on). The HC and PHY GDSCs are already modelled as
`power-domains` in `milos.dtsi`, so no `vdd-hba`/`vdd-phy-gdsc` supply is needed.
The stock runtime DT has `reset-gpios = <&tlmm 167 GPIO_ACTIVE_LOW>`; the mainline SoC node does not, so the board override supplies it.

`vccq` is 1.2 V on L5F, straight from the stock runtime DT. The 8 GB 3a port
omitted it; do not copy that omission.

## Partition table (stock, 4 KiB logical sectors)

| LUN | Size | Role |
|---|---|---|
| `sda` | 234 GiB | `super` (`sda6`), `userdata` (`sda13`), metadata, persist |
| `sdb` | 20 MiB | `xbl_a`, `xbl_config_a` |
| `sdc` | 20 MiB | `xbl_b`, `xbl_config_b` |
| `sdd` | 32 MiB | `ddr`, `cdt`, `ALIGN_TO_128K_1` |
| `sde` | 4 GiB | firmware and A/B `boot`, `dtbo`, `vendor_boot`, `recovery`, `uefi` |
| `sdf` | 32 MiB | `modemst1/2`, `fsg`, `fsc` |

`super` is `/dev/sda6`, not `/dev/sda11` (that is `metadata`). The rootfs plan and
`deviceinfo_super_partitions` must use `sda6`.

## Patch

`0001-arm64-dts-qcom-milos-enable-ufs.patch` adds the HC and PHY regulators,
current limits and `status = "okay"` to `milos-nothing-asteroids.dts`.

## Remaining blockers

1. **ICE / hardware key manager.** The stock host maps ICU/ICE windows
   (`0x1d88000`, `0x1d90000`). Mainline `milos.dtsi` already has `qcom,ice =
   <&ice>`, but the ICE node and `CONFIG_QCOM_ICE` must be present and the
   firmware key state must be understood before encrypted `userdata` is usable.
2. **UFS PHY match.** `milos` has `qcom,milos-qmp-ufs-phy`; stock is
   `qcom,ufs-phy-qmp-v4-crow`. Compare the PHY init tables before trusting the
   mainline config on hardware.
3. **Gear limits.** Stock restricts RX/TX HS gear. Copy the limits only after
   link-up is proven; start unrestricted.
4. **Rootfs location.** Do not repartition. Simplest is a rootfs label on
   `userdata` or inside `super` via `make-dynpart-mappings`.
5. **LUN count.** Mainline will enumerate six SCSI LUNs, as stock does. The rootfs
   label lookup must not assume `sda`.

## Host compile check

The override applies to `milos-7.3.y` and the DTB compiles. `cpp` + `dtc` produce
a 104 KiB DTB; the only warnings are the pre-existing `unique_unit_address`
(`/memory@0` vs `/soc@0`), DSI graph and USB graph warnings. The compiled cells
are correct: `vcc-max-microamp = 800000`, `vccq2-max-microamp = 750000`,
`vdda-phy-max-microamp = 140120`.

`fp6_defconfig` already sets `CONFIG_SCSI_UFS_QCOM=y` and
`CONFIG_SCSI_UFS_CRYPTO=y`; the latter selects `QCOM_INLINE_CRYPTO_ENGINE`, and
`PHY_QCOM_QMP_UFS` defaults on with `PHY_QCOM_QMP`. No config fragment is needed
for the node to bind.

Compile-time success is not link-up. The next test is a temporary boot with the
firmware FDT and `pmos.debug-shell`, then `dmesg | grep -i ufs`.

## Pro-specific facts

- Panel is a Visionox RM69220 with DSC (540x8 slices, 30 bpp, inverted-DBV
  backlight, ESD 0x9c). Mainline `panel-raydium-rm69220.c` has no matching
  descriptor. The UFS probe uses the firmware framebuffer, so the panel is not
  a probe dependency.
- The stock map has two carve-outs that the upstream reserved list does not
  describe: `oem_vm@f7c00000` (0x4c00000) and `trust_ui_vm@f3800000`
  (0x4400000). The board patch now reserves both. Do not build a private DTB
  without them.
- Remoteproc firmware lives under `qcom/milos/nothing/asteroidspro/`.
- The Pro panel reset is GPIO 12, not TLMM 102.
