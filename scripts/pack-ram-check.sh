#!/bin/bash
# Pack a locally built Image into the verified A059P pmOS template.
# Usage: pack-ram-check.sh pmos-boot.img Image probe.dtb boot.img
set -euo pipefail
[ "$#" = 4 ] || { echo "expected pmos-boot.img Image probe.dtb boot.img" >&2; exit 2; }
[ ! -e "$4" ] || { echo "output already exists" >&2; exit 1; }
root=$(cd "$(dirname "$0")/.." && pwd)
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
# Run 52282888346, pmos-boot.img only. Never accept the UFS image.
echo "80a61c5abdb220ca9220c3afee49dd8a6f0f0ebf4bb15dd983986c3291da3dd2  $1" | sha256sum -c -
python3 - "$1" "$2" "$3" "$tmp" <<'PY'
from pathlib import Path
import struct, subprocess, sys
template, image, dtb, tmp = map(Path, sys.argv[1:])
def pad(data):
    return data + bytes(-len(data) % 4096)
boot = template.read_bytes()
payload = boot[4096:4096 + struct.unpack_from('<I', boot, 8)[0]]
d, k, _, n, _, r = struct.unpack_from('<6Q', payload, 64)
def decompile(blob):
    return subprocess.check_output(['dtc', '-q', '-I', 'dtb', '-O', 'dts'], input=blob)
# Keep all hardware data identical to the verified Pro template.
expected = decompile(payload[d:k]).replace(b'console=ttyMSM0,115200n8 ',
                                          b'console=ttyMSM0,115200n8 console=ttyGS0 ')
board = dtb.read_bytes()
if decompile(board) != expected or b'console=ttyGS0' not in expected:
    sys.exit('unexpected Pro DTB or missing GS0 console')
prefix = bytearray(payload[:d] + pad(board))
struct.pack_into('<Q', prefix, 72, len(prefix))
kernel = image.read_bytes()
if kernel[:2] != b'MZ' or kernel[56:60] != b'ARMd':
    sys.exit('expected a bare arm64 EFI Image')
(tmp / 'base.gz').write_bytes(payload[r:r+n])
(tmp / 'payload').write_bytes(prefix + pad(kernel))
PY
ir=$tmp/ir
python3 "$root/scripts/cpio-tool.py" extract "$tmp/base.gz" "$ir"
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
import struct, sys
tmp, image = map(Path, sys.argv[1:])
p = bytearray((tmp / 'payload').read_bytes())
rd = (tmp / 'rd.gz').read_bytes()
if len(p) + len(rd) >= 0x3ff0000:
    sys.exit('payload overlaps the shim stack')
struct.pack_into('<QQ8sQ', p, 80, image.stat().st_size, len(rd), rd[:8], len(p))
(tmp / 'payload').write_bytes(p + rd)
PY
python3 "$root/scripts/mkbootimg/mkbootimg.py" --header_version 4 --kernel "$tmp/payload" \
	--os_version 16.0.0 --os_patch_level 2025-09 --cmdline 'console=tty0 console=ttyGS0' -o "$4"
sha256sum "$4"
