#!/usr/bin/env python3
"""Measure single-frequency components in a raw s16le PCM window.

Usage: analyze_mix.py <file.pcm> <start_s> <end_s> <freq_hz> [freq_hz ...]
Assumes mono s16le at 48000 Hz (the Cardputer-ADV virtual I2S rate).
Prints the amplitude of each frequency in the requested window.
"""
import math
import struct
import sys

path = sys.argv[1]
start = float(sys.argv[2])
end = float(sys.argv[3])
freqs = [float(x) for x in sys.argv[4:]]
RATE = 48000.0

data = open(path, "rb").read()
samples = struct.unpack("<%dh" % (len(data) // 2), data)
seg = samples[int(start * RATE):int(end * RATE)]


def amplitude(freq):
    re = im = 0.0
    for n, value in enumerate(seg):
        angle = 2.0 * math.pi * freq * n / RATE
        re += value * math.cos(angle)
        im -= value * math.sin(angle)
    return 2.0 * math.hypot(re, im) / len(seg)


print(f"file={path} window={start:.2f}-{end:.2f}s samples={len(seg)} rate={RATE:.0f}")
for f in freqs:
    print(f"  {f:7.1f} Hz  amplitude={amplitude(f):8.1f}")
