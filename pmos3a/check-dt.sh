#!/bin/bash
# Compile the RAM board and optionally apply one experimental overlay offline.
# As in build-dtb.sh, use the kernel board DTS, not the early stub next to this script.
set -eu
p=$(cd "$(dirname "$0")" && pwd)
k=$(realpath "${DTS_TREE:?set DTS_TREE to a milos-7.2.y checkout}")
q=$k/arch/arm64/boot/dts/qcom
out=$p/out/check
mkdir -p "$out"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cp "$p/milos-nothing-asteroids-ram.dts" "$work/ram.dts"
truncate -s 1048576 "$work/abl-placeholder.bin"
compile() {
    cpp -nostdinc -I "$k/include" -I "$q" -I "$q/.." -I "$work" -undef -D__DTS__ \
        -x assembler-with-cpp "$1" -o "$work/tree.pp"
    dtc -q -@ -i "$work" -I dts -O dtb -o "$2" "$work/tree.pp"
}
compile "$work/ram.dts" "$out/ram.dtb"
if [ "$#" -gt 0 ]; then
    name=$(basename "$1" .dtso)
    compile "$1" "$out/$name.dtbo"
    fdtoverlay -i "$out/ram.dtb" -o "$out/$name.dtb" "$out/$name.dtbo"
    echo "$out/$name.dtb"
else
    echo "$out/ram.dtb"
fi
