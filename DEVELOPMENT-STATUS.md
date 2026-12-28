# A059P Mainline Linux Bring-up — Development Update

**Device:** Nothing Phone (3a) Pro (A059P)  
**Platform:** Qualcomm SM7635 / Milos  
**Project status:** Active development — not boot-ready  
**Last updated:** 2026-12-28

## Progress

The A059P mainline Linux bring-up has progressed through device identification, memory mapping, device-tree development, kernel compilation, and initial boot-environment preparation.

### Completed engineering work

- Created a dedicated A059P device-tree configuration.
- Incorporated the stock 13-bank memory layout and captured the runtime map from the device.
- Preserved and audited reserved-memory and CMA regions.
- Passed targeted device-tree schema validation in an earlier validation stage; later standalone validation exposed inherited schema findings that remain unresolved.
- Investigated Qualcomm remoteproc dependencies and firmware relationships.
- Built an initial firstboot device tree and minimal initramfs.
- Successfully compiled the mainline kernel Image.
- Investigated Android boot-image structure and potential temporary boot handoff requirements.
- Documented reproducibility findings, including initramfs archive metadata nondeterminism.

### Milestone 7B — Firstboot remoteproc safety and artifact integrity

The firstboot-only device tree now explicitly disables Linux attachment to all four Qualcomm remoteproc nodes:

- ADSP
- MPSS
- WPSS
- CDSP

The overrides are isolated to the firstboot DTS; the shared Milos board DTS was not changed. The compiled firstboot DTB was decompiled and inspected to verify the disabled states. This is a Linux-side device-tree policy only: Android's currently running remote processors were not stopped, reconfigured, or otherwise modified.

**Artifact and packaging checks recorded for this milestone:**

- Authoritative firstboot DTS and postmarketOS package sidecar match byte-for-byte.
- Authoritative DTS SHA-256: `74edd6418be04df44764e3871eabf0f3f604fc122f7dadc33502d3c01a9bd587`.
- Package sidecar SHA-512: `b1b495f17cc12d57490952c093cecaf3dc45039d37ec08de6e0bef365ced1559a7aa44d37111b8341569d2f4c8cf40f98f484e3c71feff93235180cb709105db`.
- Compiled firstboot DTB: 67,930 bytes; SHA-256 `6ac1277934786a77e3e6abeeea1b17e02107d14124746861230dd1dfe100494f`.
- All four APKBUILD source checksums passed.
- All 44 entries in `REPRODUCIBLE_INPUTS.sha256` passed `sha256sum -c`.

The DTB build and source-integrity checks are host-side evidence. They do not establish successful boot or safe hardware handoff.

### Current development

**Milestone 7 — Reproducible builds**

Kernel compilation has completed. A reproducible firstboot DTB build and matching artifact hash have been recorded for the current candidate. A final clean-checkout rebuild and broader clean-worktree validation remain outstanding.

**Milestone 8 — UFS dependency audit**

Investigating controller and PHY dependencies, including clocks, resets, regulators, power domains, interconnects, IOMMU, and pinctrl. The initramfs-only configuration remains separate from any subsequent UFS-enabled configuration.

**UFS now probes on hardware.** The stock DT, supplies, current limits, reset GPIO and GPT are captured, and a RAM-only probe boot enumerated the controller, PHY and all six LUNs with no defer. The board override is correct. The CI image with the released kernel boots to a visible framebuffer console, a USB shell and read-only mounts of the stock dynamic partitions. The kernel built from source has not booted yet; CI now builds it with the released kernel's own config and GCC, untested on hardware.

**Milestone 8B — UFS probe payload (CI)**

A manual GitHub Actions workflow (`.github/workflows/ufs-probe.yml`) builds the `milos-7.3.y` `Image` and the A059P DTB with the UFS board override, packs them with a throwaway Alpine initramfs that prints the UFS / PHY / SCSI probe result to `tty0`, and assembles a UniXNU FAT payload. The workflow does not produce an Android boot image; that still requires the Silicium / `unixnu` chain.

As of 2026-12-27 the workflow passes `Configure` and `Build Image and DTB` — the UFS-enabled kernel compiles and the expected `CONFIG_SCSI_UFS_QCOM`, `CONFIG_PHY_QCOM_QMP_UFS` and `CONFIG_QCOM_INLINE_CRYPTO_ENGINE` symbols are present. An earlier failure in the patch-apply step (an unclosed quote in the workflow) and a root-owned-file failure in the initramfs packing step have both been fixed; the corrected payload build is being re-run.

This is a build-host result only. It does not establish that the probe payload boots or that UFS enumerates on hardware.

### Outstanding work

- Reconcile the static reserved-memory list with the captured stock map: `oem_vm`, `trust_ui_vm`, `adsp_heap`, `qseecom`, secure CDSP, non-secure display, debug kinfo, mem dump and demura are still absent.
- Investigate the DTC duplicate unit-address warning involving `/memory@0` and `/soc@0` (cosmetic; different parents).
- Complete clean-checkout reproducibility validation.
- Probe the rewritten UFS board override on hardware; validate the `milos` PHY tables against the stock `qcom,ufs-phy-qmp-v4-crow` configuration. The RAM probe payload is built in CI for this step.
- Resolve the ICE / hardware key manager before encrypted `userdata` is usable.
- Verify the A059P bootloader handoff and image packaging requirements.
- Establish a reliable hardware diagnostic and recovery procedure.
- Conduct the first controlled device execution test only after the preceding safety requirements are satisfied.

## Important limitations

postmarketOS v26.06 (the Phone (3a) port's rootfs, mainline Linux 7.2) boots on the A059P from RAM only (`fastboot boot`) to Plasma Mobile. There is no installed system: everything is lost on reboot. The rootfs and kernel come from qu33rl1nk/pmos-nothing-phone-3a.

No stock boot images or partitions have been modified as part of the current firstboot investigation. Android remote processors have not been stopped or modified. Nothing has been flashed; every device boot was a temporary RAM boot.

Kernel compilation, DTB inspection, checksum verification, and host-side tests are not evidence of successful hardware operation or a verified bootloader handoff.

**This project remains experimental and is not boot-ready.**

The goal is a reproducible, maintainable mainline Linux foundation for the Nothing Phone (3a) Pro, with postmarketOS as the intended userspace.
