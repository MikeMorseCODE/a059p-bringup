#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""check_symbols.py IMAGE KERNELDIR MODULE...

The modules are built without a full kernel build, so modpost cannot tell whether every symbol will
be there. Look for each undefined one in: the modules themselves, the exports of the stock modules
they sit on (by source), and the export table of the released Image."""
import array
import pathlib
import re
import subprocess
import sys


def image_exports(b):
    """The names in __ksymtab: struct kernel_symbol is three 32-bit offsets relative to themselves:
    value, name, namespace. The table is a run of entries whose second field leads to a name."""
    word = array.array('i', b[:len(b) // 4 * 4])
    ident = re.compile(rb'[A-Za-z_][A-Za-z0-9_.]*\0')

    def name(i):
        t = 4 * i + word[i] if 0 <= i < len(word) else -1
        m = ident.match(b, t) if 0 <= t < len(b) else None
        return m.group()[:-1].decode() if m else None

    # these two are exported by every kernel: start there and walk both ways
    seeds = set()
    for known in (b'_printk\0', b'__kmalloc_noprof\0'):
        at = {m.start() for m in re.finditer(re.escape(known), b)}
        seeds |= {i for i, v in enumerate(word) if 4 * i + v in at and name(i - 3) and name(i + 3)}
    out = set()
    for seed in seeds:
        run = set()
        for step in (-3, 3):
            i = seed
            while (n := name(i)):
                run.add(n)
                i += step
        if len(run) > 1000:
            out |= run
    return out


image = image_exports(pathlib.Path(sys.argv[1]).read_bytes())
print(len(image), 'symbols exported by the Image')
if len(image) < 5000:
    sys.exit('export table not found')
src = pathlib.Path(sys.argv[2])
mods = sys.argv[3:]
# modules of the release that stay as they are; snd-q6apm.ko is built here (q6apm.c,
# audioreach.c and topology.c), so its exports come from the modules themselves
STOCK = ['sound/soc/qcom/qdsp6/' + f for f in
         ('q6dsp-common.c', 'q6dsp-lpass-ports.c', 'q6dsp-lpass-clocks.c', 'q6prm.c')] + \
        ['sound/soc/qcom/common.c', 'sound/soc/qcom/sdw.c']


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
        elif name in image:
            where['Image'] += 1
        else:
            bad.append(f'{pathlib.Path(m).name}: {name}')
    print(pathlib.Path(m).name, where)
if 'a059p_spkprot_ready' not in own:
    bad.append('the interlock symbol is gone')
if bad:
    sys.exit('not found: ' + ', '.join(bad))
