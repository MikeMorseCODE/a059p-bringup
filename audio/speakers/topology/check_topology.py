#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Fail if the topology offers any way around the speaker protection, or if the microphone path is
not there.

usage: check_topology.py Nothing-Phone-3a-Pro.conf   (the m4 output that alsatplg compiles)"""
import re
import sys

t = open(sys.argv[1]).read()
t = re.sub(r'^\s*#.*$', '', t, flags=re.M)
bad = []


def names(kind):
    return re.findall(r'Section%s\."([^"]+)"' % kind, t)


play = [n for n in names('PCM') if 'Playback' in n]
if play != ['MultiMedia1 Playback']:
    bad.append(f'playback front ends: {play}')
capture = [n for n in names('PCM') if 'Capture' in n]
if capture != ['MultiMedia3 Capture']:
    bad.append(f'capture front ends: {capture}')
sources = [w for w in names('Widget') if re.search(r'(i2s_tx|dma_tx)', w)]
if sources != ['device120.codec_dma_tx1']:
    bad.append(f'capture devices: {sources}')
if names('TLV') or 'Volume' in ' '.join(names('ControlMixer')):
    bad.append('a volume control exists')
if 'compress' in t.lower():
    bad.append('compressed offload')
vol = [w for w in names('Widget') if 'vol_ctrl' in w]
if vol != ['stream0.vol_ctrl0']:
    bad.append(f'fixed attenuation modules: {vol}')
ids = {int(x, 0) for x in re.findall(r'AR_TKN_U32_MODULE_ID\s+"?(0x[0-9A-Fa-f]+)', t)}
if 0x0700101B not in ids:
    bad.append('VOL_CTRL module id missing')
if 0x07001002 in ids:
    bad.append('GAIN module')
sinks = [w for w in names('Widget') if re.search(r'(i2s_rx|dma_rx|dp_rx|codec_dma)', w) and
         'tx' not in w]
if len(sinks) != 1:
    bad.append(f'playback devices: {sinks}')
print('front ends', play, capture, 'sinks', sinks, 'sources', sources, 'attenuation', vol, 'modules', sorted(map(hex, ids)))
if bad:
    sys.exit('topology: ' + '; '.join(bad))
