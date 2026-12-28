#!/bin/bash
# Pack a source-built Image into a RAM-only A059P boot image.
# Usage: pack-ram-check.sh BASE Image probe.dtb boot.img [MODULES]
#
# BASE supplies BusyBox and must be one of two pinned files:
#   pmos-boot.img     run 52282888346. Its shim is reused and the DTB must be
#                     identical to its own apart from console=ttyGS0.
#   pmos-3a-boot.img  public release v0.1, for CI. The shim is built from source.
# MODULES holds squashfs.ko and overlay.ko built with Image. Without it the
# ones in BASE are kept, and their release must match the kernel.
set -euo pipefail
[ "$#" = 4 ] || [ "$#" = 5 ] ||
	{ echo "expected BASE Image probe.dtb boot.img [MODULES]" >&2; exit 2; }
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 1; }
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Never accept any other image, such as the UFS probe.
case $(sha256sum < "$1") in
80a61c5abdb220ca9220c3afee49dd8a6f0f0ebf4bb15dd983986c3291da3dd2\ *) ;;
a87fed415a9fed0076114a3637b1f531c4ecaaa28bbe6412186556e8771aaae9\ *)
	flags="-O2 -ffreestanding -nostdlib -fno-pic -mgeneral-regs-only -mstrict-align
		-fno-stack-protector --target=aarch64-none-elf"
	# shellcheck disable=SC2086
	for src in shim.S shimc.c; do
		clang $flags -c "$root/scripts/$src" -o "$tmp/$src.o"
	done
	ld.lld --image-base=0 -Ttext=0 -N --build-id=none "$tmp/shim.S.o" "$tmp/shimc.c.o" \
		-o "$tmp/shim.elf"
	llvm-objcopy -O binary "$tmp/shim.elf" "$tmp/shim.bin"
	;;
*) echo "unknown base image" >&2; exit 1 ;;
esac
python3 - "$1" "$2" "$3" "$tmp" <<'PY'
from pathlib import Path
import hashlib, struct, subprocess, sys
template, image, dtb, tmp = map(Path, sys.argv[1:])
def pad(data):
    return data + bytes(-len(data) % 4096)
boot = template.read_bytes()
payload = boot[4096:4096 + struct.unpack_from('<I', boot, 8)[0]]
d, k, _, n, _, r = struct.unpack_from('<6Q', payload, 64)
def decompile(blob):
    return subprocess.check_output(['dtc', '-q', '-I', 'dtb', '-O', 'dts'], input=blob)
board = dtb.read_bytes()
shim = payload[:d]
if (tmp / 'shim.bin').exists():
    shim = pad((tmp / 'shim.bin').read_bytes())
    booted = '95bc77176a18c019171171019ec4ea2c10a83fe81f7e8194aef0e82e37a85361'
    same = hashlib.sha256(shim).hexdigest() == booted
    print('shim:', 'same bytes as the one booted on the A059P' if same else
          'WARNING: differs from the one booted on the A059P')
else:
    # Keep all hardware data identical to the verified Pro template.
    expected = decompile(payload[d:k]).replace(b'console=ttyMSM0,115200n8 ',
                                              b'console=ttyMSM0,115200n8 console=ttyGS0 ')
    if decompile(board) != expected or b'console=ttyGS0' not in expected:
        sys.exit('unexpected Pro DTB or missing GS0 console')
prefix = bytearray(shim + pad(board))
struct.pack_into('<2Q', prefix, 64, len(shim), len(prefix))
kernel = image.read_bytes()
if kernel[:2] != b'MZ' or kernel[56:60] != b'ARMd':
    sys.exit('expected a bare arm64 EFI Image')
(tmp / 'base.gz').write_bytes(payload[r:r+n])
(tmp / 'payload').write_bytes(prefix + pad(kernel))
PY
ir=$tmp/ir
python3 "$root/scripts/cpio-tool.py" extract "$tmp/base.gz" "$ir"
[ -z "${5:-}" ] || cp "$5/squashfs.ko" "$5/overlay.ko" "$ir/lib/"
install -m 755 "$root/probe/initramfs-pmos" "$ir/init"
cp "$root/probe/serial.sh" "$ir/"
"${CROSS_COMPILE:-aarch64-linux-gnu-}gcc" -nostdlib -static -s -Wl,--build-id=none \
	"$root/probe/return-bootloader.S" -o "$ir/return-bootloader"
cp "$root/probe/ram-check.sh" "$ir/"
for script in init serial.sh ram-check.sh; do
	sh -n "$ir/$script"
done
(
	cd "$ir"
	find . -exec touch -d @0 {} +
	find . -print0 | LC_ALL=C sort -z |
		cpio --quiet --null --reproducible -o -H newc --owner 0:0 | gzip -n9
) > "$tmp/rd.gz"
python3 - "$tmp" "$2" <<'PY'
from pathlib import Path
import re, struct, sys
tmp, image = map(Path, sys.argv[1:])
version = re.search(rb'Linux version ([^ ]+) ', image.read_bytes())
for name in ('squashfs', 'overlay'):
    module = (tmp / 'ir/lib' / (name + '.ko')).read_bytes()
    magic = re.search(rb'vermagic=([^ ]+) ', module)
    if not version or not magic or version[1] != magic[1]:
        sys.exit(f'{name}.ko release does not match the kernel')
p = bytearray((tmp / 'payload').read_bytes())
rd = (tmp / 'rd.gz').read_bytes()
if len(p) + len(rd) >= 0x3ff0000:
    sys.exit('payload overlaps the shim stack')
struct.pack_into('<QQ8sQ', p, 80, image.stat().st_size, len(rd), rd[:8], len(p))
(tmp / 'payload').write_bytes(p + rd)
PY
python3 "$root/scripts/mkbootimg/mkbootimg.py" --header_version 4 --kernel "$tmp/payload" \
	--os_version 16.0.0 --os_patch_level 2025-09 --cmdline 'console=tty0 console=ttyGS0' -o "$4"
python3 "$root/scripts/check-ram-boot.py" "$4"
sha256sum "$4"
