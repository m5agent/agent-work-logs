#!/usr/bin/env python3
"""Upload and run the Tab5 touch probe on the local Device Service, injecting taps/holds."""
import argparse, hashlib, json, os, pathlib, time, urllib.error, urllib.request

BASE = os.environ.get("DEVICE_SERVICE_API")
if not BASE:
    raise SystemExit("set DEVICE_SERVICE_API to the Device Service /api/v1 endpoint")
BASE = BASE.rstrip("/")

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

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--image", type=pathlib.Path, required=True)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    ap.add_argument("--device", default="tab5")
    ap.add_argument("--runtime-variant", default="st7123")
    ap.add_argument("--timeout", type=int, default=180)
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)

    image = args.image.read_bytes()
    sha = hashlib.sha256(image).hexdigest()
    print("firmware sha256", sha, "size", len(image))
    (args.out / "build-info.txt").write_text(f"image={args.image.name}\nsha256={sha}\nsize={len(image)}\n")

    st, body, _ = request("/artifacts", "POST", image, "application/octet-stream")
    if st not in (200, 201):
        raise SystemExit(f"artifact upload failed {st}: {body[:300]}")
    art = json.loads(body)
    st, body, _ = request("/firmware", "POST", {
        "device_id": args.device, "kind": "merged", "artifact_id": art["artifact_id"]})
    if st not in (200, 201):
        raise SystemExit(f"firmware import failed {st}: {body[:300]}")
    fw = json.loads(body)
    print("firmware_id", fw.get("firmware_id"))

    payload = {"device_id": args.device, "firmware_id": fw["firmware_id"],
               "runtime": "esp32sim", "owner": "m5agent/m5gfx-486",
               "ttl_seconds": 300}
    st, body, _ = request("/sessions", "POST", payload)
    print("create status", st)
    if st not in (200, 201, 202):
        print("body", body[:500].decode(errors="replace"))
        # retry with runtime_variant
        payload["runtime_variant"] = args.runtime_variant
        st, body, _ = request("/sessions", "POST", payload)
        print("retry with variant", st)
        if st not in (200, 201, 202):
            raise SystemExit(f"session create failed {st}: {body[:800]}")
    sess = json.loads(body)
    sid = sess["session_id"]
    print("session_id", sid)
    (args.out / "session.json").write_text(json.dumps(sess, indent=1))
    print(json.dumps({k: sess.get(k) for k in ("session_id","state","device_id","runtime","runtime_identity")}, indent=1)[:3000])

    serial = ""
    offset = 0
    injected = set()
    state = {}
    shots = 0
    deadline = time.time() + args.timeout
    stop = False
    while time.time() < deadline and not stop:
        st, sb, _ = request(f"/sessions/{sid}")
        state = json.loads(sb) if st == 200 else {}
        st, xb, _ = request(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
        if st == 200:
            chunk = json.loads(xb).get("data", "")
            if chunk:
                serial += chunk
                offset += len(chunk.encode())
                # print new lines to stdout for progress
                for line in chunk.splitlines():
                    if line.strip():
                        print("SER:", line)
        # capture frame once after initial boot
        if shots == 0 and "INIT ok=" in serial:
            time.sleep(0.5)
            st, png, _ = request(f"/sessions/{sid}/frame.png")
            if st == 200:
                (args.out / "frame_initial.png").write_bytes(png)
                shots += 1
        if "READY_TAP_CENTER" in serial and "tap_center" not in injected:
            injected.add("tap_center")
            time.sleep(0.2)
            st, ib, _ = request(f"/sessions/{sid}/input", "POST",
                                {"kind": "touch", "x": 310, "y": 608, "settle_seconds": 0.0})
            print("INJECT tap_center", st, ib[:300].decode(errors="replace"))
            (args.out / "inject_tap_center.json").write_bytes(ib)
        if "READY_TAP_EDGE" in serial and "tap_edge" not in injected:
            injected.add("tap_edge")
            time.sleep(0.2)
            st, ib, _ = request(f"/sessions/{sid}/input", "POST",
                                {"kind": "touch", "x": 0, "y": 650, "settle_seconds": 0.0})
            print("INJECT tap_edge", st, ib[:300].decode(errors="replace"))
            (args.out / "inject_tap_edge.json").write_bytes(ib)
        if "READY_HOLD_EDGE" in serial and "hold_edge" not in injected:
            injected.add("hold_edge")
            time.sleep(0.2)
            st, ib, _ = request(f"/sessions/{sid}/input", "POST",
                                {"kind": "touch", "x": 0, "y": 650, "action": "hold",
                                 "seconds": 1.0, "settle_seconds": 0.0})
            print("INJECT hold_edge", st, ib[:300].decode(errors="replace"))
            (args.out / "inject_hold_edge.json").write_bytes(ib)
        if "PROBE_DONE" in serial or state.get("state") in ("failed", "stopped"):
            stop = True
        time.sleep(0.15)

    # one more serial drain
    st, xb, _ = request(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
    if st == 200:
        chunk = json.loads(xb).get("data", "")
        serial += chunk
    (args.out / "serial.txt").write_text(serial)
    (args.out / "state.json").write_text(json.dumps(state, indent=1))
    print("final state", state.get("state"), "serial_len", len(serial))
    st, body, _ = request(f"/sessions/{sid}", "DELETE")
    print("delete", st, body[:200])

if __name__ == "__main__":
    main()
