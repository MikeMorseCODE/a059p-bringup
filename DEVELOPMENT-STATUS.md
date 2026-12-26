# A059P Mainline Linux Bring-up — Development Update

**Device:** Nothing Phone (3a) Pro (A059P)  
**Platform:** Qualcomm SM7635 / Milos  
**Project status:** Active development — not boot-ready  
**Last updated:** 2026-12-25

## Progress

The A059P mainline Linux bring-up has progressed through device identification, memory mapping, device-tree development, kernel compilation, and initial boot-environment preparation.

### Completed engineering work

- Created a dedicated A059P device-tree configuration.
- Incorporated and audited the stock 14-bank memory layout.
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

### Outstanding work

- Resolve the unexplained 30 MiB difference between the candidate/saved memory map and the captured runtime FDT / `/proc/iomem` evidence.
- Investigate the DTC duplicate unit-address warning involving `/memory@0` and `/soc@0`.
- Complete clean-checkout reproducibility validation.
- Finalize the UFS dependency audit.
- Verify the A059P bootloader handoff and image packaging requirements.
- Establish a reliable hardware diagnostic and recovery procedure.
- Conduct the first controlled device execution test only after the preceding safety requirements are satisfied.

## Important limitations

No successful mainline Linux boot has been demonstrated on the A059P.

No stock boot images or partitions have been modified as part of the current firstboot investigation. Android remote processors have not been stopped or modified. No flashing or device boot attempt was performed for this milestone.

Kernel compilation, DTB inspection, checksum verification, and host-side tests are not evidence of successful hardware operation or a verified bootloader handoff.

**This project remains experimental and is not boot-ready.**

The goal is a reproducible, maintainable mainline Linux foundation for the Nothing Phone (3a) Pro, with postmarketOS as the intended userspace.
