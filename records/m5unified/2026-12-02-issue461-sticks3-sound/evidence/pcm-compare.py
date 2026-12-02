#!/usr/bin/env python3
"""Compare the PCM prefix produced by the StickS3 probe builds.

Usage: pcm-compare.py pcm-030.bin pcm-031.bin pcm-030g031.bin

The virtual StickS3 speaker capture starts at the first nonzero I2S output, so
the files are aligned at the first tone and can be compared byte for byte.
"""
import hashlib
import sys


def main(paths):
    blobs = [open(p, 'rb').read() for p in paths]
    for p, b in zip(paths, blobs):
        print(f'{p}: {len(b)} bytes sha256={hashlib.sha256(b).hexdigest()}')
    n = min(len(b) for b in blobs)
    print(f'common prefix: {n} bytes = {n / 2 / 22050.0:.3f} s at 22050 Hz mono s16le')
    for p, b in zip(paths, blobs):
        print(f'{p}: prefix sha256={hashlib.sha256(b[:n]).hexdigest()}')
    print('all prefixes equal:', len({b[:n] for b in blobs}) == 1)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    main(sys.argv[1:])
