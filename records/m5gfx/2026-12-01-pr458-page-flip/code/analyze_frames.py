#!/usr/bin/env python3
"""Decode Device Service frame PNGs (8-bit RGB/RGBA, filters 0-4) and report pixel stats."""
import struct, sys, zlib, hashlib, collections

def decode(path):
    data = open(path, 'rb').read()
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    pos = 8
    idat = b''
    w = h = bd = ct = None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos+4])[0]
        typ = data[pos+4:pos+8]
        chunk = data[pos+8:pos+8+ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, bd, ct, comp, filt, inter = struct.unpack('>IIBBBBB', chunk)
            assert bd == 8 and inter == 0, (bd, inter)
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    assert ct in (2, 6), ct
    bpp = 3 if ct == 2 else 4
    raw = zlib.decompress(idat)
    stride = w * bpp
    out = bytearray(h * stride)
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]; p += 1
        line = bytearray(raw[p:p+stride]); p += stride
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i-bpp]) & 0xFF
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif f == 3:
            for i in range(stride):
                a = line[i-bpp] if i >= bpp else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif f == 4:
            for i in range(stride):
                a = line[i-bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i-bpp] if i >= bpp else 0
                pp = a + b - c
                pa, pb, pc = abs(pp-a), abs(pp-b), abs(pp-c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 0xFF
        elif f != 0:
            raise ValueError(f)
        out[y*stride:(y+1)*stride] = line
        prev = line
    return w, h, bpp, bytes(out)

def main(paths):
    for path in paths:
        w, h, bpp, px = decode(path)
        colors = collections.Counter()
        n = 0
        for i in range(0, len(px), bpp):
            colors[px[i:i+3]] += 1
            n += 1
        top, cnt = colors.most_common(1)[0]
        sha = hashlib.sha256(px).hexdigest()
        print(f"{path}: {w}x{h} px={n} unique={len(colors)} dominant={tuple(top)} {cnt*100.0/n:.2f}% raw_sha256={sha}")

if __name__ == '__main__':
    main(sys.argv[1:])
