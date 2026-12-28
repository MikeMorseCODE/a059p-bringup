#!/usr/bin/env python3
"""Check modules against the released kernel: vermagic, and every undefined
symbol exported by the Image or by another module of the set.

usage: check-modules.py BOOT_IMG VERMAGIC MODULE.ko...

BOOT_IMG is qu33rl1nk's released boot image: a shim, whose header holds the
offset and size of the bare Image. The Image is searched for NUL-terminated
names, tail matches included because the linker merges string tails. That can
miss a problem (a name that is a string but not an export), never invent one.
"""
import re
import struct
import subprocess
import sys

boot, vermagic, mods = open(sys.argv[1], "rb").read(), sys.argv[2], sys.argv[3:]
size = struct.unpack_from("<I", boot, 8)[0]
payload = boot[4096:4096 + size]
off, length = struct.unpack_from("<2Q", payload, 72)
image = payload[off:off + length]
if image[56:60] != b"ARMd":
    sys.exit("no arm64 Image in the boot image")
release = vermagic.split()[0]
if b"Linux version " + release.encode() not in image:
    sys.exit(f"Image is not {release}")


def nm(*args):
    return subprocess.check_output(["aarch64-linux-gnu-nm", *args], text=True)


ours = set()
for m in mods:
    ours |= set(re.findall(r" __ksymtab_(\S+)", nm(m)))

bad = 0
for m in mods:
    got = re.search(rb"\0vermagic=([^\0]*)|^vermagic=([^\0]*)", open(m, "rb").read())
    got = (got.group(1) or got.group(2)).decode().strip() if got else None
    undef = [l.split()[-1] for l in nm("-u", m).splitlines() if l.strip()]
    missing = [s for s in undef if s not in ours and s.encode() + b"\0" not in image]
    ok = got == vermagic and not missing
    bad += not ok
    print(f"{'ok  ' if ok else 'FAIL'} {m}: {len(undef)} symbols, vermagic '{got}'")
    for s in missing:
        print(f"     not exported by the released Image: {s}")
sys.exit(bool(bad))
