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
TONE_DBFS = -56.0       # stage c, peak in the file; the ADSP takes another 6 dB off
TONE2_DBFS = -40.0      # stage d
MELODY_DBFS = -26.0     # stage e, loudest note; the protection allows -24.1 peak and -30 RMS
# Beethoven, Ode to Joy: frequency, length in eighths, who plays (left, right). Starts 14 dB softer.
MELODY = ([(f, 2, 1, 0) for f in (659.26, 659.26, 698.46, 783.99)] +
          [(f, 2, 0, 1) for f in (783.99, 698.46, 659.26, 587.33)] +
          [(f, 2, 1, 1) for f in (523.25, 523.25, 587.33, 659.26)] +
          [(659.26, 3, 1, 1), (587.33, 1, 1, 1), (587.33, 4, 1, 1)])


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


def melody():
    left, right = [], []
    eighth = 5 * RATE // sum(n for _, n, _, _ in MELODY)
    for k, (hz, n, l, r) in enumerate(MELODY):
        amp = 10 ** ((MELODY_DBFS - max(0, 14 - 2 * k)) / 20) * 32768
        for i in range(n * eighth):
            t = i / RATE
            v = sum(a * math.sin(2 * math.pi * hz * h * t) for h, a in ((1, .7), (2, .2), (3, .1)))
            v *= amp * math.exp(-2.5 * t) * min(1, i / 480, (n * eighth - 1 - i) / 480)
            left.append(round(v * l))
            right.append(round(v * r))
    return left, right


def app():
    """As an application plays it: full level, two voices, both sides. The protection turns it down."""
    out = []
    eighth = 5 * RATE // sum(n for _, n, _, _ in MELODY)
    for hz, n, _, _ in MELODY:
        for i in range(n * eighth):
            t = i / RATE
            v = sum(a * math.sin(2 * math.pi * f * h * t) for f, g in ((hz, 1), (hz / 1.5, .6))
                    for h, a in ((1, g), (2, .6 * g), (3, .45 * g), (4, .3 * g), (5, .2 * g)))
            out.append(v * math.exp(-1.2 * t) * min(1, i / 480, (n * eighth - 1 - i) / 480))
    top = max(map(abs, out))
    return [round(v / top * 0.9 * 32767) for v in out]


def main():
    out = pathlib.Path(sys.argv[1])
    out.mkdir(parents=True, exist_ok=True)
    tone, tone2 = sine(TONE_DBFS), sine(TONE2_DBFS)
    zero = [0] * RATE
    assert max(map(abs, tone)) <= 52 and max(map(abs, tone2)) <= 328 and len(tone) == len(tone2) == RATE
    write(out / 'silence.wav', zero, zero)
    write(out / 'tone-left.wav', tone, zero)
    write(out / 'tone-right.wav', zero, tone)
    write(out / 'tone2-left.wav', tone2, zero)
    write(out / 'tone2-right.wav', zero, tone2)
    left, right = melody()
    assert max(map(abs, left + right)) <= 10 ** (MELODY_DBFS / 20) * 32768 and len(left) <= 5 * RATE
    write(out / 'melody.wav', left, right)
    tune = app()
    write(out / 'app-test.wav', tune, tune)


main()
