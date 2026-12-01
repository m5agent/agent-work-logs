#!/usr/bin/env python3
"""Measure the M5.Buzzer tone in a raw s16le PCM capture.

Usage: analyze_pcm.py <file.pcm> [sample_rate_hz]
The virtual Cardputer-ADV I2S capture is mono s16le at 48000 Hz.
A square wave's stable half-period is expected to be rate/(2*frequency) samples.
"""
import struct
import sys
from collections import Counter

path = sys.argv[1]
rate = int(sys.argv[2]) if len(sys.argv) > 2 else 48000
data = open(path, "rb").read()
samples = list(struct.unpack("<%dh" % (len(data) // 2), data))

runs = []
last = samples[0] >= 0
count = 1
for value in samples[1:]:
    sign = value >= 0
    if sign == last:
        count += 1
    else:
        runs.append(count)
        last = sign
        count = 1
runs.append(count)

hist = Counter(r for r in runs if r >= 4)
print(f"file={path} bytes={len(data)} samples={len(samples)} "
      f"duration_s={len(samples)/rate:.3f} rate={rate}")
print("stable half-period histogram:", hist.most_common(6))
for half, count_runs in sorted(hist.items(), key=lambda kv: -kv[1])[:4]:
    frequency = rate / (2.0 * half)
    print(f"  half={half:4d} samples  f={frequency:8.1f} Hz  "
          f"runs={count_runs:5d}  total_ms={count_runs*half*1000.0/rate:8.1f}")
