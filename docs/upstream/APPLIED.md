# Local upstream backport progress

Base: `milos-7.2.y` at `ae506b2c9129` (`ae506b2c9` in this checkout).
Kernel worktree: `/code/milos-7.2-upstream`, branch `a059p/upstream-power-ufs`.
`probe/series` lists the patches the build applies. It holds the eight power
patches below, then the same Nura and Pro
board patches as the source workflow. Add further patches to that file, after
the board override. Replaying all ten patches in a separate
Git index reproduced the working tree exactly (tree object
`2911c550a80fcb84d46ff75699c88263138ed6bc`).

## Applied from `docs/upstream/incoming/power`

- `pd-charger/20260820-02-typec-disable-cc-debounce-on-stop.patch`
- `fuel-gauge/20260727-02-battmgr-terminate-fw-strings.patch`
- `fuel-gauge/20260731-03-battmgr-uaf-on-remove.patch`
- `fuel-gauge/20261007-05-battmgr-usb-input-current-limit.patch`
- `fuel-gauge/20261012-07-battmgr-usb-adap-type.patch`
- `fuel-gauge/20261013-08-battmgr-notify-supplies-online.patch`
- `fuel-gauge/20261118-15-battmgr-negative-temperature.patch`
- `battery-thermal/20260722-01-adc-tm5-gen3-pmic5-gen3-support.patch`

## UFS

The 7.2 base already contains the Milos portions of all three submitted patches.
The initial context failures on 001 and 003 gave a misleading result.

- 001 adds `qcom,milos-ufshc` to two lists. Both are present in
  `Documentation/devicetree/bindings/ufs/qcom,sc7180-ufshc.yaml`.
- 002 passes the reverse application check for the PHY binding.
- 003 has the same four blocks of additions in `phy-qcom-qmp-ufs.c` after
  whitespace normalization. These cover the PHY tables, regulator loads,
  two-lane G4 configuration and compatible match.

The board override adds the Pro supply and reset wiring and the two VM
carve-outs. This test does not include suspend or bandwidth patches 004–006.

## Power patches needing rebasing

- `fuel-gauge/20261102-10-battmgr-uaf-pmic-glink-unbind.patch`
- `fuel-gauge/20261118-16-battmgr-ack-payload-errors.patch`
- `fuel-gauge/20261203-20-battmgr-lock-in-enable-worker.patch`
- `soc-dts/xpower-02-usb-vbus-regulator-pm8550b.patch`

These still fail `git apply --check` after the eight applied patches. They are
excluded from this build.

## RAM test image

The `ram-boot` job in `.github/workflows/a059p-bringup-artifacts.yml` builds the
image on every push and uploads it as `a059p-ram-boot-<sha>`. It runs
`scripts/build-ram-boot.sh`, which also works by hand on a clean kernel checkout:

```sh
sh scripts/build-ram-boot.sh KERNEL pmos-3a-boot.img OUT
```

It uses GCC 13 and `probe/config-release.aarch64` with `probe/ram-boot.config`
merged over it. The latter turns on `TYPEC_TCPM`, `TYPEC_QCOM_PMIC`,
`QCOM_SPMI_ADC5_GEN3`, `QCOM_SPMI_ADC_TM5_GEN3` and `U_SERIAL_CONSOLE`.
`LOCALVERSION_AUTO` is off and the script sets the release to
`7.2.0-gae506b2c9129-dirty`, the name in the release image's modules.
The type-C and ADC changes otherwise compile out. The Pro tree describes
PMIC GLINK and lacks the direct PMIC TCPM and ADC-TM Gen3 devices, so
compiling these drivers does not exercise their stop or thermal trip paths.

Use the Pro RAM DTB from the workflow's preprocessing step and the bare
arm64 Image. `scripts/check-ram-boot.py` reads the finished boot.img back and
checks the kernel's embedded config, the 13 memory banks, the initrd
placeholders, ramoops at 0x81f20000, both GS0 console arguments, the module
releases and the order of the UFS lock and `switch_root`.

To repack an Image built elsewhere:

```sh
CROSS_COMPILE=aarch64-linux-gnu- scripts/pack-ram-check.sh \
  pmos-boot.img out/arch/arm64/boot/Image probe.dtb boot.img
```

The packer accepts two base images, by hash:

- `pmos-boot.img` from
  [run 52282888346](https://github.com/MikeMorseCODE/a059p-bringup/actions/runs/52282888346).
  The artifact expires on 2027-01-11. The packer reuses its shim and requires
  the same DTB apart from the added `console=ttyGS0` argument.
- `pmos-3a-boot.img` from the public v0.1 release, used by CI. The shim is
  built from source, and clang 18 gives the same bytes as the one above.

Both routes gave the same boot.img from the same Image and DTB. BusyBox comes
from the base image. The filesystem modules do too, unless a directory with
newly built ones is passed as the fifth argument, as CI does. Both the Android header and the DTB boot arguments include
`console=ttyGS0`. The shim passes the latter to Linux. The source-built
kernel needs `CONFIG_U_SERIAL_CONSOLE=y` for printk on GS0. Regardless of
printk support, the initramfs attaches the shell descriptors directly to
GS0 and streams `/dev/kmsg` on GS1. Waiting for the size line has no timeout.
The RAM check includes an explicit `/return-bootloader` helper, also copied
to `/usr/local/bin` in the RAM overlay for use after switch_root.

On this PC bootloader fastboot uses `18d1:d00d` with WinUSB. Linux uses
`18d1:d003` with usbser. Keep both CDC interfaces on usbser. GS1 (MI_02,
COM21) streams kernel messages independently. At 115200 baud on GS0 (MI_00,
COM20), send `ping` followed by LF and check for `GS0 PONG`. Send `shell`
and check for `GS0 SHELL`. Read `/tmp/ram-report` in the RAM check image.
Send `exit` and wait for `GS0 HEADER` before sending the normal
`SIZE [EPOCH]` line and rootfs. Direct size-first senders remain supported.

The RAM check image checks the SHA-256 of the known 931393536-byte SquashFS
and verifies read-only mode on all six UFS disks and their partitions
before switching root. It never needs a partition flash.

`scripts/ram-boot.py` is the runner for the PC with the phone. It allows only
`fastboot devices`, `getvar` and `boot`, runs the serial checks above, sends the
rootfs and then returns the phone to the bootloader. With `--stay-booted` it
leaves postmarketOS running:

```sh
python3 ram-boot.py boot.img rootfs.sqfs --sha256 HASH --serial SERIAL --stay-booted
```

`python3 tests/serial-ram.py` exercises both entry modes and the zero-size
shell fallback with an unread GS1. A 256 KiB binary stream passed through
the shell and another 256 KiB passed after the transfer header. This also
passed with the template's ARM64 BusyBox running under QEMU user mode.
