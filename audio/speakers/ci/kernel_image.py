#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""kernel_image.py pmos-3a-boot.img OUT: the bare Image, as in .github/workflows/ufs-probe.yml."""
import struct
import sys

b = open(sys.argv[1], 'rb').read()
size, = struct.unpack_from('<I', b, 8)
p = b[4096:4096 + size]
off, n = struct.unpack_from('<2Q', p, 72)
image = p[off:off + n]
assert image[:2] == b'MZ' and image[56:60] == b'ARMd'
open(sys.argv[2], 'wb').write(image)
