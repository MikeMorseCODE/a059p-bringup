#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-only
"""Write the test signals of TEST-PLAN.md: make_wavs.py OUTDIR. 48 kHz, stereo, 16 bit, 1 s."""
import math
import pathlib
import struct
import sys
import wave

RATE = 48000
FADE = RATE // 20       # 50 ms at both ends
TONE_HZ = 1000
TONE_DBFS = -50.0       # stage c, peak in the file; the ADSP takes another 12 dB off
TONE2_DBFS = -34.0      # stage d; below both limits of the protection, -30 peak and -36 RMS


def write(path, left, right):
    with wave.open(str(path), 'wb') as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(b''.join(struct.pack('<hh', *f) for f in zip(left, right)))


def sine(dbfs):
    amp = 10 ** (dbfs / 20) * 32768
    return [round(amp * math.sin(2 * math.pi * TONE_HZ * i / RATE) *
                  min(1, i / FADE, (RATE - 1 - i) / FADE)) for i in range(RATE)]


def main():
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    tone, tone2 = sine(TONE_DBFS), sine(TONE2_DBFS)
    zero = [0] * RATE
    assert max(map(abs, tone)) <= 104 and max(map(abs, tone2)) <= 654 and len(tone) == len(tone2) == RATE
    write(out / 'silence.wav', zero, zero)
    write(out / 'tone-left.wav', tone, zero)
    write(out / 'tone-right.wav', zero, tone)
    write(out / 'tone2-left.wav', tone2, zero)
    write(out / 'tone2-right.wav', zero, tone2)


main()
