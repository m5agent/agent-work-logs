#!/usr/bin/env python3
"""Run the flip probe and sample the screen + serial on a fixed wall-clock cadence.

Writes one frame per sample and a timeline.json; prints a compact timeline so the
delay between a serial marker and the scanout change is visible.
"""
import argparse, hashlib, json, os, pathlib, struct, time, urllib.error, urllib.request, zlib

BASE = os.environ["DEVICE_SERVICE_API"].rstrip("/")  # root of the Device Service API, e.g. https://host/api/v1


def request(path, method="GET", payload=None, content_type="application/json", timeout=180):
    body = payload
    if isinstance(payload, (dict, list)):
        body = json.dumps(payload).encode()
    req = urllib.request.Request(BASE + path, data=body, method=method)
    if body is not None:
        req.add_header("Content-Type", content_type)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, r.read(), dict(r.headers)
    except urllib.error.HTTPError as e:
        return e.code, e.read(), dict(e.headers)


def quick_sample(png_bytes, rows=24):
    """Decode the first `rows` scanlines of an 8-bit RGB/RGBA PNG and return sample colours."""
    data = png_bytes
    assert data[:8] == b'\x89PNG\r\n\x1a\n'
    pos, idat, w, h, bd, ct = 8, b'', None, None, None, None
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos+4])[0]
        typ = data[pos+4:pos+8]
        chunk = data[pos+8:pos+8+ln]
        pos += 12 + ln
        if typ == b'IHDR':
            w, h, bd, ct, comp, filt, inter = struct.unpack('>IIBBBBB', chunk)
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    assert bd == 8, bd
    bpp = 3 if ct == 2 else 4
    raw = zlib.decompress(idat)
    stride = w * bpp
    prev = bytearray(stride)
    p = 0
    lines = []
    for y in range(min(rows, h)):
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
        prev = line
        if y in (2, 8, 16):
            lines.append(tuple(line[(w//2)*bpp:(w//2)*bpp+3]))
    return w, h, lines


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--image", type=pathlib.Path, required=True)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    ap.add_argument("--device", required=True)
    ap.add_argument("--runtime", required=True)
    ap.add_argument("--interval", type=float, default=1.0)
    ap.add_argument("--seconds", type=float, default=50.0)
    ap.add_argument("--owner", default="m5agent/m5gfx-pr-458")
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)

    image = args.image.read_bytes()
    st, body, _ = request("/artifacts", "POST", image, "application/octet-stream")
    art = json.loads(body)
    st, body, _ = request("/firmware", "POST", {
        "device_id": args.device, "kind": "merged", "artifact_id": art["artifact_id"]})
    fw = json.loads(body)
    st, body, _ = request("/sessions", "POST", {
        "device_id": args.device, "firmware_id": fw["firmware_id"],
        "runtime": args.runtime, "owner": args.owner, "ttl_seconds": 420})
    sess = json.loads(body)
    sid = sess["session_id"]
    print("session", sid, "firmware", fw.get("sha256"))

    serial = ""
    offset = 0
    begin = time.monotonic()
    rows = []
    i = 0
    marks = []
    while time.monotonic() - begin < args.seconds:
        st, xb, _ = request(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
        if st == 200:
            chunk = json.loads(xb).get("data", "")
            if chunk:
                serial += chunk
                offset += len(chunk.encode())
                for line in chunk.splitlines():
                    if any(k in line for k in ("SHOW_", "FLIPS", "PROBE_DONE", "BEGIN ", "REJECT ")):
                        marks.append({"t": round(time.monotonic() - begin, 2), "line": line.strip()})
        st, png, _ = request(f"/sessions/{sid}/frame.png")
        t = round(time.monotonic() - begin, 2)
        if st == 200:
            w, h, cols = quick_sample(png)
            (args.out / f"frame_{i:03d}.png").write_bytes(png)
            row = {"t": t, "frame": i, "size": [w, h], "colors": cols,
                   "sha256": hashlib.sha256(png).hexdigest()}
        else:
            row = {"t": t, "frame": i, "error": st}
        rows.append(row)
        i += 1
        time.sleep(args.interval)

    (args.out / "timeline.json").write_text(json.dumps({"marks": marks, "rows": rows}, indent=1))
    (args.out / "serial.txt").write_text(serial)
    print("marks:")
    for m in marks:
        print("  ", m["t"], m["line"])
    print("frames:")
    last = None
    for r in rows:
        col = r.get("colors", [-1])[-1] if "colors" in r else r.get("error")
        if col != last:
            print("  ", r["t"], r["frame"], col)
            last = col
    st, body, _ = request(f"/sessions/{sid}", "DELETE")


if __name__ == "__main__":
    main()
