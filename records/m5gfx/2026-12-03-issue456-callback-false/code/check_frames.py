#!/usr/bin/env python3
"""Check the three captured frames of the M5GFX #456 callback/false probe.

Each frame i is drawn with a known background, a centred rectangle colour and a
white mark bar in the top-left (8 px per mark) so each capture identifies itself.
The capture must show that background at (8,8) and that rectangle at the centre.
"""
import hashlib, json, struct, sys, zlib

SCENES = [
    {"bg": (0, 255, 0),   "fg": (255, 0, 0),   "mark": 1},  # FRAME0: 0x07E0 / 0xF800, normal flip
    {"bg": (0, 0, 255),   "fg": (255, 255, 0), "mark": 2},  # FRAME1: 0x001F / 0xFFE0, after callback replacement
    {"bg": (255, 255, 0), "fg": (0, 0, 255),   "mark": 3},  # FRAME2: 0xFFE0 / 0x001F, after callback replacement
]


def decode(path):
    data = open(path, "rb").read()
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos, idat, w, h, bd, ct = 8, b"", None, None, None, None
    while pos < len(data):
        ln = struct.unpack(">I", data[pos:pos + 4])[0]
        typ = data[pos + 4:pos + 8]
        chunk = data[pos + 8:pos + 8 + ln]
        pos += 12 + ln
        if typ == b"IHDR":
            w, h, bd, ct, comp, filt, inter = struct.unpack(">IIBBBBB", chunk)
            assert bd == 8 and inter == 0, (bd, inter)
        elif typ == b"IDAT":
            idat += chunk
        elif typ == b"IEND":
            break
    assert ct in (2, 6), ct
    bpp = 3 if ct == 2 else 4
    raw = zlib.decompress(idat)
    stride = w * bpp
    out = bytearray(h * stride)
    prev = bytearray(stride)
    p = 0
    for y in range(h):
        f = raw[p]
        p += 1
        line = bytearray(raw[p:p + stride])
        p += stride
        if f == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i - bpp]) & 0xFF
        elif f == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif f == 3:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif f == 4:
            for i in range(stride):
                a = line[i - bpp] if i >= bpp else 0
                b = prev[i]
                c = prev[i - bpp] if (i >= bpp and y > 0) else 0
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                pr = a if (pa <= pb and pa <= pc) else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 0xFF
        elif f != 0:
            raise ValueError(f)
        out[y * stride:(y + 1) * stride] = line
        prev = line
    return w, h, bpp, bytes(out)


def pixel(px, w, bpp, x, y):
    o = (y * w + x) * bpp
    return tuple(px[o:o + 3])


def main(paths):
    rows = []
    ok_all = True
    for i, path in enumerate(paths):
        w, h, bpp, px = decode(path)
        corner = pixel(px, w, bpp, 8, 8)
        centre = pixel(px, w, bpp, w // 2, h // 2)
        want = SCENES[i]
        mark = want["mark"]
        bar_in = pixel(px, w, bpp, 4, 4)
        bar_out = pixel(px, w, bpp, 8 * mark + 4, 4)
        ok = (corner == want["bg"] and centre == want["fg"]
              and bar_in == (255, 255, 255) and bar_out == want["bg"])
        ok_all = ok_all and ok
        row = {
            "frame": i,
            "file": path,
            "size": [w, h],
            "corner_8_8": list(corner),
            "centre": list(centre),
            "mark_bar": {"in": list(bar_in), "out": list(bar_out), "width_px": 8 * mark},
            "expected": {"bg": list(want["bg"]), "fg": list(want["fg"])},
            "match": ok,
            "sha256": hashlib.sha256(px).hexdigest(),
        }
        rows.append(row)
        print(json.dumps(row))
    print("ALL_MATCH" if ok_all else "MISMATCH")
    return 0 if ok_all else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
