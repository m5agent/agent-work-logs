#!/usr/bin/env python3
"""Patch UIFlow2 NVS configuration (Wi-Fi credentials / boot option) inside a
merged ESP32 flash image, recomputing the NVS entry CRCs.

Usage:
  patch_nvs.py IN.bin OUT.bin --ssid SSID --password PASS [--boot-option 1] [--tz TZ]

Verified against the M5Stack UIFlow2.0 StickS3 v2.5.3 merged image:

  page header CRC32   = zlib.crc32(page[4:28], 0xFFFFFFFF)
  entry CRC32         = zlib.crc32(entry[0:4] + key[16] + inline[8], 0xFFFFFFFF)
  string "data CRC32" = zlib.crc32(u16 size + string + NUL, ...)  -> stored inline[4:8]
  string inline[0:2]  = len(string)+1 (NUL included), inline[2:4] = 0xFFFF
"""
from __future__ import annotations

import argparse
import struct
import sys
import zlib

CRC_INIT = 0xFFFFFFFF
PAGE_SIZE = 4096
ENTRY_OFFSET = 64
NVS_TYPE_STR = 0x21
NVS_TYPE_U8 = 0x01


def crc(data: bytes) -> int:
    return zlib.crc32(data, CRC_INIT) & 0xFFFFFFFF


def entry_crc(e: bytes) -> int:
    """e is the 32-byte entry header."""
    return crc(e[0:4] + e[8:24] + e[24:32])


def find_partition(img: bytes, label: str) -> tuple[int, int]:
    base = 0x8000
    for i in range(32):
        e = img[base + i * 32 : base + (i + 1) * 32]
        if len(e) < 32:
            break
        magic, _t, _s = struct.unpack("<HBB", e[0:4])
        if magic != 0x50AA:
            break
        off, size = struct.unpack("<II", e[4:12])
        name = e[12:28].rstrip(b"\x00").decode("ascii", "replace")
        if name == label:
            return off, size
    raise SystemExit(f"partition {label!r} not found")


def iter_entries(img: bytes, off: int, size: int):
    """Yield (page_offset, entry_offset, ns, type, span, key)."""
    for p in range(size // PAGE_SIZE):
        pbase = off + p * PAGE_SIZE
        pos = pbase + ENTRY_OFFSET
        while pos < pbase + PAGE_SIZE:
            e = img[pos : pos + 32]
            ns, ty, span, _chunk = struct.unpack("<BBBB", e[0:4])
            if ns == 0xFF and ty == 0xFF:
                break
            key = e[8:24].split(b"\x00")[0].decode("ascii", "replace")
            yield pbase, pos, ns, ty, span, key
            pos += 32 * max(1, span)


def read_str(img: bytes, pos: int) -> str:
    size = struct.unpack("<H", img[pos + 24 : pos + 26])[0]
    return img[pos + 32 : pos + 32 + size - 1].decode("utf-8", "replace")


def span_of(img, pos: int) -> int:
    """Entry layout: [0]=nsIndex [1]=type [2]=span [3]=chunkIndex."""
    return img[pos + 2]


def entry_len(img, pos: int) -> int:
    return 32 * max(1, span_of(img, pos))


def write_str(img: bytearray, pos: int, value: str) -> None:
    span = span_of(img, pos)
    payload = value.encode("utf-8") + b"\x00"
    size = len(payload)
    if size > 32 * (span - 1):
        raise SystemExit(f"value too long for span={span} ({size} bytes)")
    img[pos + 24 : pos + 26] = struct.pack("<H", size)
    img[pos + 26 : pos + 28] = b"\xff\xff"
    img[pos + 28 : pos + 32] = struct.pack("<I", crc(payload))
    chunk = payload + b"\xff" * (32 * (span - 1) - len(payload))
    img[pos + 32 : pos + 32 + len(chunk)] = chunk
    img[pos + 4 : pos + 8] = struct.pack("<I", entry_crc(bytes(img[pos : pos + 32])))


def write_u8(img: bytearray, pos: int, value: int) -> None:
    span = span_of(img, pos)
    if span != 1:
        raise SystemExit(f"u8 entry has span={span}")
    img[pos + 24 : pos + 32] = bytes([value]) + b"\xff" * 7
    img[pos + 4 : pos + 8] = struct.pack("<I", entry_crc(bytes(img[pos : pos + 32])))


def verify(img: bytes, off: int, size: int) -> list[str]:
    bad = []
    for p in range(size // PAGE_SIZE):
        pbase = off + p * PAGE_SIZE
        state, seq = struct.unpack("<II", img[pbase : pbase + 8])
        if state in (0xFFFFFFFF, 0xFFFFFFF8):
            continue
        stored = struct.unpack("<I", img[pbase + 28 : pbase + 32])[0]
        if stored != crc(img[pbase + 4 : pbase + 28]):
            bad.append(f"page {p} header CRC mismatch")
    for _pb, pos, _ns, ty, span, key in iter_entries(img, off, size):
        stored = struct.unpack("<I", img[pos + 4 : pos + 8])[0]
        if stored != entry_crc(img[pos : pos + 32]):
            bad.append(f"entry {key!r} CRC mismatch")
        if ty == NVS_TYPE_STR:
            sz = struct.unpack("<H", img[pos + 24 : pos + 26])[0]
            dcrc = struct.unpack("<I", img[pos + 28 : pos + 32])[0]
            payload = img[pos + 32 : pos + 32 + sz]
            if dcrc != crc(payload):
                bad.append(f"string {key!r} data CRC mismatch")
        if ty == NVS_TYPE_U8 and span != 1:
            bad.append(f"u8 {key!r} unexpected span")
    return bad


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("src")
    ap.add_argument("dst")
    ap.add_argument("--ssid")
    ap.add_argument("--password")
    ap.add_argument("--boot-option", type=int)
    ap.add_argument("--tz")
    ap.add_argument("--dry-run", action="store_true")
    a = ap.parse_args()

    img = bytearray(open(a.src, "rb").read())
    nvs_off, nvs_size = find_partition(img, "nvs")
    print(f"nvs partition: offset=0x{nvs_off:x} size=0x{nvs_size:x}")
    print("before:", verify(img, nvs_off, nvs_size) or "all CRCs OK")

    wanted = {"ssid0": a.ssid, "pswd0": a.password, "tz": a.tz, "boot_option": a.boot_option}
    if not any(v is not None for v in wanted.values()):
        raise SystemExit("nothing to do")

    done = []
    for _pb, pos, _ns, ty, span, key in iter_entries(img, nvs_off, nvs_size):
        if key not in wanted or wanted[key] is None:
            continue
        if key == "boot_option":
            write_u8(img, pos, wanted[key])
            done.append(f"boot_option={wanted[key]}")
        else:
            old = read_str(img, pos)
            write_str(img, pos, wanted[key])
            done.append(f"{key}: {old!r} -> {len(wanted[key])} chars (type=0x{ty:02x} span={span})")
            if key == "tz":
                done[-1] = f"tz: {old!r} -> {wanted[key]!r}"

    print("patched:", ", ".join(done))
    orig = open(a.src, "rb").read()
    touched = sorted({o for o in range(len(img)) if img[o] != orig[o]})
    if touched:
        lo, hi = touched[0], touched[-1]
        print(f"changed bytes: {len(touched)} between 0x{lo:x} and 0x{hi:x}")
        outside = [o for o in touched if not (nvs_off <= o < nvs_off + nvs_size)]
        if outside:
            raise SystemExit(f"refusing: {len(outside)} changed bytes outside the nvs partition")
    problems = verify(img, nvs_off, nvs_size)
    print("after :", problems or "all CRCs OK")
    if problems:
        return 1
    if not a.dry_run:
        open(a.dst, "wb").write(img)
        print(f"wrote {a.dst}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
