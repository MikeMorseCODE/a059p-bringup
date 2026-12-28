# A059P bring-up toolkit

Tooling and development work for mainline Linux / postmarketOS on the **Nothing Phone (3a) Pro** (`A059P`, Qualcomm SM7635 / "Milos").

> [!WARNING]
> **Experimental — RAM-boot bring-up only; not an installable or daily-use system.** Mainline Linux has been manually booted on A059P to an initramfs/test shell using both the released reference kernel and a source-built kernel produced by this repository's CI workflow. The RAM-boot path has also demonstrated the framebuffer console, USB serial shell, and read-only enumeration of the six UFS LUNs. This does not establish a complete, reliable postmarketOS installation, full phone hardware support, or a verified persistent boot chain. Do not flash these experimental artifacts.

**Current development status:** [DEVELOPMENT-STATUS.md](DEVELOPMENT-STATUS.md)

## Current status

| Area | State |
|---|---|
| A059P-specific device tree and device identity | Implemented; targeted schema validation passed |
| Stock memory map and reserved-memory layout | Runtime map captured from the device; 30 MiB claim resolved (4 MiB ramoops split, not 30); static reserved list still shorter than stock |
| Mainline kernel Image | Host build completed |
| Firstboot DTB | Host build completed |
| Original minimal firstboot initramfs | Built and inspected on host; distinct from the later RAM diagnostic image that has booted to a test shell |
| Milestone 7 reproducibility | Final clean-checkout rebuild and matching hash record pending |
| Milestone 8 UFS dependency audit | **Probed on hardware: UFS binds, six LUNs and GPT enumerate, no probe defer.** Working image: release `probe-2026-12-28` |
| Bootloader handoff / recovery | Not yet verified on this device |
| Mainline Linux boot on A059P | Manually demonstrated to an initramfs/test shell with both the released reference kernel and the CI-built source kernel; CI builds and checks the RAM-only `boot.img` but does not operate the phone |

See [the development status report](DEVELOPMENT-STATUS.md) for completed work, active milestones, and limitations.

## Development approach

The bring-up is being handled in staged, reviewable steps:

1. Establish device identity, memory layout, and a dedicated A059P device tree.
2. Validate device-tree bindings and audit hardware dependencies.
3. Build a minimal firstboot kernel and initramfs without assuming internal UFS is available.
4. Complete reproducibility and boot-chain investigations.
5. Verify a safe, diagnosable boot handoff and recovery path before any controlled device execution test.
6. Add peripheral and storage support only after the relevant dependencies are understood.

The firstboot configuration is intentionally distinct from a subsequent UFS-enabled configuration. Do not treat an experimental UFS patch or a successful host build as evidence that the phone can boot.

## Repository contents

This repository contains host-side bring-up tools, postmarketOS packaging work, payload and diagnostic scripts, and regression tests. The tooling can validate artifacts and exercise failure-handling paths against test fixtures; those checks do not prove operation on the phone.

| Path | Purpose |
|---|---|
| `0001-arm64-dts-qcom-milos-enable-ufs.patch` | Enables the existing milos UFS host/PHY nodes with the stock rails and current limits; still not a firstboot prerequisite |
| `docs/MEMORY-MAP.md` | Runtime memory map, 30 MiB resolution and reserved-list gap |
| `docs/UFS.md` | Stock UFS description, supplies, partition table and remaining blockers |
| `docs/evidence/` | Raw runtime evidence |
| `a059p-fixes.patch` | Device-package fixes |
| `pmaports/device-nothing-asteroids/` | postmarketOS device package work |
| `DEVICE-PACKAGE-CHECKLIST.md` | Device package review checklist |
| `BRINGUP-TEST-PROCEDURE.md` | Staged bring-up test procedure |
| `scripts/build-initramfs.sh` | Builds and verifies an initramfs in a suitable pmOS environment |
| `scripts/inject-boot-dump.sh` | Adds the diagnostic dump to a built initramfs |
| `initramfs/asteroids-boot-dump.sh` | Boot diagnostic dump |
| `scripts/assemble-unixnu-payload.sh` | Assembles a UniXNU payload |
| `scripts/check-payload.sh` | Validates payload contents |
| `scripts/diagnose-boot.sh` | Classifies diagnostic boot output |
| `scripts/ufs-layout.sh` | Read-only storage survey helper |
| `scripts/rootfs-plan.sh` | Generates a rootfs plan from a storage survey |
| `scripts/cpio-tool.py` | newc cpio reader/writer |
| `tests/regress.sh` | Regression suite |
| `ci/apk.sh` | APK packaging checks |

## Host-side tooling

Typical requirements include:

- `python3` and `gzip`.
- `dosfstools` and `mtools` for FAT payload assembly and checks.
- `pmbootstrap` and an aarch64 rootfs for a real postmarketOS initramfs build.
- A compatible Milos mainline kernel tree for device-tree builds.

Run the host-side checks:

```sh
make check
make test
```

These commands test the toolkit and its fixtures. They do not boot or validate the A059P hardware.

## Install

```sh
make install PREFIX=/usr/local
asteroids-diagnose-boot --help
```

Installs the tree under `share/asteroids-port/` with thin wrappers in `bin/`.

## Package as an APK

```sh
make apk
cp dist/apk/APKBUILD dist/apk/asteroids-port-tools-0.1.0.tar.gz \
    <pmaports>/testing/asteroids-port-tools/
pmbootstrap build asteroids-port-tools
```

The APKBUILD is generated from `packaging/APKBUILD.in`. Replace any placeholder maintainer information before submitting to pmaports.

The aport integrity checks can be run on a Linux host:

```sh
sh ci/apk.sh
```

For the full Alpine/abuild check, see the packaging workflow and script.

## Tests

```sh
make test
make update-goldens
```

The regression suite uses stubbed `mkinitfs`, `dmesg`, `blkid`, framebuffer targets, and synthetic logs. It checks expected messages, ordering, markers, verdicts, and payload contents. It does not prove anything about the phone.

## Project boundaries and safety

- A temporary RAM boot to an initramfs/test shell has been demonstrated; this is not an installed or daily-use system.
- CI builds and checks artifacts but does not run a phone; hardware results come from separate manual tests.
- Do not flash experimental artifacts or modify stock boot images, partitions, or bootloader state based solely on host build results.
- Keep the initramfs-only firstboot configuration separate from later UFS-enabled work.
- Keep device-specific changes and validation evidence documented and reviewable.
- `deviceinfo_flash_method="none"` and `generate_bootimg="false"` remain conservative until a postmarketOS initramfs is observed booting on hardware.

The goal is a reproducible, maintainable mainline Linux foundation for the Nothing Phone (3a) Pro, with postmarketOS as the intended userspace. Contributions and technical review are welcome; please distinguish host-side validation from hardware-tested results.
