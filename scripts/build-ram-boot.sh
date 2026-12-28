#!/bin/sh
# Build the RAM-only A059P boot.img from source. Used by CI and by hand.
#
#   build-ram-boot.sh KERNEL BASE_IMG OUT
#
# KERNEL    clean milos-mainline/linux checkout at probe/BASE_COMMIT.
#           The patches in probe/series are applied to it.
# BASE_IMG  image that supplies BusyBox, see pack-ram-check.sh
# OUT       new directory: boot.img, Image, probe.dtb, kernel.config,
#           modules/ and SHA256SUMS. Objects stay in OUT/obj.
set -eu
[ "$#" = 3 ] || { sed -n '2,11p' "$0" | sed 's/^# \{0,1\}//'; exit 2; }
root=$(CDPATH='' cd -- "$(dirname -- "$0")/.." && pwd)
kernel=$(CDPATH='' cd -- "$1" && pwd)
base=$(realpath "$2")
mkdir "$3"
out=$(CDPATH='' cd -- "$3" && pwd)
obj=$out/obj
mkdir "$obj" "$out/modules"

[ "$(git -C "$kernel" rev-parse HEAD)" = "$(cat "$root/probe/BASE_COMMIT")" ] ||
	{ echo "kernel is not at probe/BASE_COMMIT" >&2; exit 1; }
[ -z "$(git -C "$kernel" status --porcelain)" ] ||
	{ echo "kernel tree is not clean" >&2; exit 1; }
grep -v '^#' "$root/probe/series" >"$obj/series"
while read -r patch; do
	echo "applying $patch"
	git -C "$kernel" apply "$root/$patch"
done <"$obj/series"

export ARCH=arm64 CROSS_COMPILE="${CROSS_COMPILE:-aarch64-linux-gnu-}"
# The release rootfs keeps its modules under this release name.
export LOCALVERSION=-gae506b2c9129-dirty
"$kernel/scripts/kconfig/merge_config.sh" -m -O "$obj" \
	"$root/probe/config-release.aarch64" "$root/probe/ram-boot.config" >/dev/null
kmake() { make -C "$kernel" O="$obj" -j"$(nproc)" "$@"; }
kmake olddefconfig
python3 "$root/scripts/check-ram-boot.py" --config "$obj/.config"

# The DTB first: it takes seconds and fails early.
dts=$kernel/arch/arm64/boot/dts
head -c 1048576 /dev/zero >"$obj/abl-placeholder.bin"
cpp -nostdinc -undef -D__DTS__ -x assembler-with-cpp -I "$kernel/include" \
	-I "$kernel/include/uapi" -I "$dts/qcom" -I "$dts" \
	"$root/probe/milos-nothing-asteroids-ram.dts" -o "$obj/probe.pp.dts"
dtc -q -@ -i "$obj" -I dts -O dtb -o "$out/probe.dtb" "$obj/probe.pp.dts"

kmake Image
# Separate run: modpost resolves the modules against the finished vmlinux.o.
kmake fs/squashfs/squashfs.ko fs/overlayfs/overlay.ko fs/f2fs/f2fs.ko \
	drivers/watchdog/gunyah_wdt.ko
cp "$obj/fs/squashfs/squashfs.ko" "$obj/fs/overlayfs/overlay.ko" \
	"$obj/fs/f2fs/f2fs.ko" "$obj/drivers/watchdog/gunyah_wdt.ko" "$out/modules/"
cp "$obj/arch/arm64/boot/Image" "$out/"
cp "$obj/.config" "$out/kernel.config"

bash "$root/scripts/pack-ram-check.sh" "$base" "$out/Image" "$out/probe.dtb" \
	"$out/boot.img" "$out/modules"
(cd "$out" && sha256sum boot.img Image probe.dtb kernel.config modules/*.ko >SHA256SUMS)
