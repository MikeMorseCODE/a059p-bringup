# A059P Mainline Linux Bring-up — Development Update

**Device:** Nothing Phone (3a) Pro (A059P)  
**Platform:** Qualcomm SM7635 / Milos  
**Project status:** Active development — not boot-ready

## Progress

The A059P mainline Linux bring-up has progressed through device identification, memory mapping, device-tree development, kernel compilation, and initial boot-environment preparation.

### Completed engineering work

- Created a dedicated A059P device-tree configuration.
- Incorporated and audited the stock 14-bank memory layout.
- Preserved and audited reserved-memory and CMA regions.
- Passed targeted device-tree schema validation.
- Investigated Qualcomm remoteproc dependencies and firmware relationships.
- Built an initial firstboot device tree and minimal initramfs.
- Successfully compiled the mainline kernel Image.
- Investigated Android boot-image structure and potential temporary boot handoff requirements.
- Documented reproducibility findings, including initramfs archive metadata nondeterminism.

### Current development

**Milestone 7 — Reproducible builds**

Kernel compilation has completed. Clean-worktree validation identified and corrected repository-path and timestamp issues. Final clean-checkout rebuild and matching artifact hashes remain outstanding.

**Milestone 8 — UFS dependency audit**

Investigating controller and PHY dependencies, including clocks, resets, regulators, power domains, interconnects, IOMMU, and pinctrl. The initramfs-only configuration remains separate from any subsequent UFS-enabled configuration.

### Outstanding work

- Complete clean-checkout reproducibility validation.
- Finalize the UFS dependency audit.
- Verify the A059P bootloader handoff and image packaging requirements.
- Establish a reliable hardware diagnostic and recovery procedure.
- Conduct the first controlled device execution test.

## Important limitations

No successful mainline Linux boot has been demonstrated on the A059P.

No stock boot images or partitions have been modified as part of the current firstboot investigation. Kernel compilation and device-tree validation are not evidence of successful hardware operation.

**This project remains experimental and is not boot-ready.**

The goal is a reproducible, maintainable mainline Linux foundation for the Nothing Phone (3a) Pro, with postmarketOS as the intended userspace.
