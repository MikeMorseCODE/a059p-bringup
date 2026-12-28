#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""check_symbols.py IMAGE KERNELDIR MODULE...

The modules are built without a full kernel build, so modpost cannot tell whether every symbol will
be there. Look for each undefined one in: the modules themselves, the exports of the stock modules
they sit on (by source), and the strings of the released Image."""
import pathlib
import re
import subprocess
import sys

image = pathlib.Path(sys.argv[1]).read_bytes()
src = pathlib.Path(sys.argv[2])
mods = sys.argv[3:]
# modules of the release that stay as they are
STOCK = ['sound/soc/qcom/qdsp6/' + f for f in
         ('q6apm.c', 'audioreach.c', 'topology.c', 'q6dsp-common.c', 'q6dsp-lpass-ports.c',
          'q6dsp-lpass-clocks.c', 'q6prm.c')] + ['sound/soc/qcom/common.c', 'sound/soc/qcom/sdw.c']


def nm(m, *opt):
    out = subprocess.run(['aarch64-linux-gnu-nm', *opt, m], check=True, capture_output=True, text=True)
    return [line.split() for line in out.stdout.splitlines()]


stock = set()
for f in STOCK:
    stock |= set(re.findall(r'EXPORT_SYMBOL(?:_GPL)?\((\w+)\)', (src / f).read_text()))
own = {s[-1][len('__ksymtab_'):] for m in mods for s in nm(m) if s[-1].startswith('__ksymtab_')}
bad = []
for m in mods:
    where = {'own': [], 'stock module': [], 'Image': 0}
    for *_, name in nm(m, '-u'):
        if name in own:
            where['own'].append(name)
        elif name in stock:
            where['stock module'].append(name)
        elif b'\0' + name.encode() + b'\0' in image:
            where['Image'] += 1
        else:
            bad.append(f'{pathlib.Path(m).name}: {name}')
    print(pathlib.Path(m).name, where)
if 'a059p_spkprot_ready' not in own:
    bad.append('the interlock symbol is gone')
if bad:
    sys.exit('not found: ' + ', '.join(bad))
