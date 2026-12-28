# A059P Mainline Linux Bring-up — Development Update

**Device:** Nothing Phone (3a) Pro (A059P)  
**Platform:** Qualcomm SM7635 / Milos  
**Project status:** Experimental; RAM-boot test path demonstrated, not an installable or daily-use system  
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

UFS controller/PHY dependency investigation has progressed to a RAM-only hardware probe. The controller, PHY, six LUNs and GPT have enumerated without deferred probe. The initramfs-only configuration remains distinct from the UFS-enabled diagnostic configuration.

**Hardware RAM-boot result:** the stock DT, supplies, current limits, reset GPIO and GPT are captured. A RAM-only hardware probe enumerated the controller, PHY and all six LUNs without deferred probe. The diagnostic image checks that all six UFS disks and their partitions are read-only before proceeding. A separately built source kernel has also been manually booted to the test shell. These are bounded hardware test results; they do not prove encrypted userdata, sustained I/O, suspend/resume, or a persistent root filesystem. CI performs the build and structural checks only; it does not boot the phone.

**Milestone 8B — UFS probe payload (CI)**

A manual GitHub Actions workflow (`.github/workflows/ufs-probe.yml`) builds the `milos-7.3.y` `Image` and the A059P DTB with the UFS board override, packs them with a throwaway Alpine initramfs that prints the UFS / PHY / SCSI probe result to `tty0`, and assembles a UniXNU FAT payload. The workflow does not produce an Android boot image; that still requires the Silicium / `unixnu` chain.

That workflow's compile and packaging results are build-host evidence only. They do not independently establish hardware behavior. The separate RAM-only hardware probe and its six-LUN/GPT result are documented above.

### Outstanding work

- Reconcile the static reserved-memory list with the captured stock map: `oem_vm`, `trust_ui_vm`, `adsp_heap`, `qseecom`, secure CDSP, non-secure display, debug kinfo, mem dump and demura are still absent.
- Investigate the DTC duplicate unit-address warning involving `/memory@0` and `/soc@0` (cosmetic; different parents).
- Complete clean-checkout reproducibility validation.
- Validate the `milos` PHY initialization tables against the stock `qcom,ufs-phy-qmp-v4-crow` configuration under repeated boots and sustained I/O; initial controller/PHY/LUN enumeration is already demonstrated.
- Resolve the ICE / hardware key manager before encrypted `userdata` is usable.
- Verify the A059P bootloader handoff and image packaging requirements.
- Establish a reliable hardware diagnostic and recovery procedure.
- Conduct the first controlled device execution test only after the preceding safety requirements are satisfied.

## Important limitations

postmarketOS v26.06 components and the Phone (3a) reference rootfs have been used for RAM-only testing on the A059P. There is no installed system; state is lost on reboot. Distinguish the observed initramfs/test-shell boot from a complete Plasma Mobile or daily-use experience.

No stock boot images or partitions have been modified as part of this work. Android remote processors have not been stopped or modified. The demonstrated device boots were temporary RAM boots.

Kernel compilation, DTB inspection, checksum verification and host-side tests are not, by themselves, evidence of hardware operation. The hardware results are the explicitly described manual RAM-boot tests. A verified persistent boot chain and recovery guarantee remain outstanding.

**This project remains experimental: RAM-boot bring-up demonstrated, but not ready for installation or daily use.**

The goal is a reproducible, maintainable mainline Linux foundation for the Nothing Phone (3a) Pro, with postmarketOS as the intended userspace.
