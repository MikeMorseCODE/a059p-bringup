#!/usr/bin/env python3
"""Check a finished A059P RAM boot.img. Reads only the image, not the build tree.

    check-ram-boot.py boot.img
    check-ram-boot.py --config .config   compare a kernel config only
"""
import gzip
import importlib.util
import io
from pathlib import Path
import re
import struct
import sys
import zlib

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('cpio_tool', ROOT / 'scripts/cpio-tool.py')
cpio = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cpio)


def need(ok, what):
    if not ok:
        sys.exit(f'[FAIL] {what}')
    print(f'[ok]   {what}')


def check_config(text):
    have = set(text.splitlines())
    for line in (ROOT / 'probe/ram-boot.config').read_text().splitlines():
        if re.match(r'CONFIG_|# CONFIG_\w+ is not set$', line):
            need(line in have, line)


def fdt(blob):
    """Return {path: {property: bytes}}."""
    st, strs = struct.unpack_from('>2I', blob, 8)
    nodes, path = {}, []
    while True:
        tok, = struct.unpack_from('>I', blob, st)
        st += 4
        if tok == 1:
            end = blob.index(b'\0', st)
            path.append(blob[st:end].decode())
            nodes['/'.join(path) or '/'] = {}
            st = (end + 4) & ~3
        elif tok == 2:
            path.pop()
        elif tok == 3:
            size, name = struct.unpack_from('>2I', blob, st)
            key = blob[strs + name:blob.index(b'\0', strs + name)].decode()
            nodes['/'.join(path) or '/'][key] = blob[st + 8:st + 8 + size]
            st += 8 + (size + 3 & ~3)
        elif tok == 9:
            return nodes


def expected_banks():
    """The 12 GB memory map written in the RAM DTS."""
    dts = (ROOT / 'probe/milos-nothing-asteroids-ram.dts').read_text()
    reg = re.search(r'memory@900000000 \{.*?reg = (.*?);', dts, re.S)[1]
    return b''.join(struct.pack('>I', int(x, 16)) for x in re.findall(r'0x[0-9a-f]+', reg))


def check_dtb(blob):
    need(blob[:4] == b'\xd0\x0d\xfe\xed', 'DTB magic')
    dt = fdt(blob)
    need(dt['/memory@900000000']['reg'] == expected_banks(), 'A059P 12 GB memory map')
    need(len(dt['/memory@0']['reg']) == 16, 'initrd memory placeholder')
    chosen = dt['/chosen']
    need(all(len(chosen[f'linux,initrd-{x}']) == 8 for x in ('start', 'end')),
         'initrd placeholders')
    args = chosen['bootargs'].rstrip(b'\0').split()
    need(b'console=ttyGS0' in args and b'rdinit=/init' in args, 'DTB console=ttyGS0')
    need(dt['/reserved-memory/ramoops@81f20000']['reg'] ==
         struct.pack('>4I', 0, 0x81f20000, 0, 0x400000), 'ramoops region')


def check_ramdisk(blob, release):
    files = {name.removeprefix('./'): (mode, data)
             for name, mode, data in cpio.read_entries(io.BytesIO(gzip.decompress(blob)))}
    for name, source in (('init', 'initramfs-pmos'), ('serial.sh', 'serial.sh'),
                         ('ram-check.sh', 'ram-check.sh')):
        need(files[name][1] == (ROOT / 'probe' / source).read_bytes(), f'ramdisk {name}')
    for name in ('init', 'return-bootloader', 'bin/busybox'):
        need(files[name][0] & 0o111, f'{name} is executable')
    init = files['init'][1].decode()
    steps = ['. /ram-check.sh', 'gs0_open', '> "$G/UDC"', 'gs1_start', 'gs0_header',
             'verify_rootfs', 'lock_disks || exec', 'exec switch_root']
    places = [init.find(step) for step in steps]
    need(-1 not in places and places == sorted(places),
         'GS0, GS1, rootfs hash and UFS lock come before switch_root')
    for name in ('squashfs', 'overlay'):
        magic = re.search(rb'vermagic=(\S+) ', files[f'lib/{name}.ko'][1])
        need(magic and magic[1] == release, f'{name}.ko is for {release.decode()}')


def check_image(boot):
    need(boot[:8] == b'ANDROID!' and struct.unpack_from('<I', boot, 40)[0] == 4,
         'Android boot header v4')
    size, ramdisk = struct.unpack_from('<2I', boot, 8)
    need(ramdisk == 0 and len(boot) == 4096 + (size + 4095 & ~4095),
         'one embedded payload, nothing truncated')
    need(b'console=ttyGS0' in boot[44:1580].rstrip(b'\0').split(), 'header console=ttyGS0')
    p = boot[4096:4096 + size]
    dtb, kernel, ksize, rsize, magic, rd = struct.unpack_from('<4Q8sQ', p, 64)
    need(p[56:60] == b'ARMd' and 112 < dtb < kernel < kernel + ksize <= rd
         and rd + rsize == size < 0x3ff0000 and magic == p[rd:rd + 8], 'shim offsets')
    image = p[kernel:kernel + ksize]
    need(image[:2] == b'MZ' and image[56:60] == b'ARMd', 'bare arm64 Image')
    version = re.search(rb'Linux version (\S+) [^\n]*', image)
    need(version, version[0].decode() if version else 'kernel version')
    start = image.find(b'IKCFG_ST')
    need(start >= 0, 'kernel embeds its config')
    check_config(zlib.decompressobj(31).decompress(image[start + 8:]).decode())
    check_dtb(p[dtb:kernel])
    check_ramdisk(p[rd:rd + rsize], version[1])


if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == '--config':
        check_config(Path(sys.argv[2]).read_text())
    elif len(sys.argv) == 2:
        check_image(Path(sys.argv[1]).read_bytes())
        print('RESULT: complete RAM boot image')
    else:
        sys.exit(__doc__)
