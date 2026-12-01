#!/usr/bin/env python3
"""Run one merged BIN on the local Device Service and capture a frame at serial markers."""
import argparse, hashlib, json, os, pathlib, time, urllib.error, urllib.request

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


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--image", type=pathlib.Path, required=True)
    ap.add_argument("--out", type=pathlib.Path, required=True)
    ap.add_argument("--device", required=True)
    ap.add_argument("--runtime", required=True)
    ap.add_argument("--variant", default=None)
    ap.add_argument("--owner", default="m5agent/m5gfx-issue-456-final")
    ap.add_argument("--timeout", type=int, default=180)
    ap.add_argument("--markers", default=None)
    args = ap.parse_args()
    args.out.mkdir(parents=True, exist_ok=True)

    image = args.image.read_bytes()
    sha = hashlib.sha256(image).hexdigest()
    print("firmware sha256", sha, "size", len(image))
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
               "runtime": args.runtime, "owner": args.owner, "ttl_seconds": 300}
    if args.variant:
        payload["variant"] = args.variant
    st, body, _ = request("/sessions", "POST", payload)
    if st not in (200, 201, 202):
        raise SystemExit(f"session create failed {st}: {body[:500]}")
    sess = json.loads(body)
    sid = sess["session_id"]
    print("session_id", sid)
    (args.out / "session.json").write_text(json.dumps(sess, indent=1))

    global START
    START = time.monotonic()
    markers = args.markers.split(",") if args.markers else ["FRAME 0", "FRAME 1", "FRAME 2", "FRAME 3", "FRAME 4", "FRAME 5", "PROBE_DONE"]
    seen = set()
    serial = ""
    offset = 0
    state = {}
    deadline = time.time() + args.timeout
    while time.time() < deadline:
        st, sb, _ = request(f"/sessions/{sid}")
        state = json.loads(sb) if st == 200 else {}
        st, xb, _ = request(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
        if st == 200:
            chunk = json.loads(xb).get("data", "")
            serial += chunk
            offset += len(chunk.encode())
        lines = [ln.strip() for ln in serial.splitlines()]
        for m in markers:
            if m not in seen and any(ln.startswith(m) for ln in lines):
                seen.add(m)
                time.sleep(0.25)
                print("capture", m, "at", round(time.monotonic()-START,2))
                st, png, _ = request(f"/sessions/{sid}/frame.png")
                if st == 200:
                    path = args.out / f"frame_{m.lower()}.png"
                    path.write_bytes(png)
                    print("captured", path.name, len(png))
                else:
                    print("frame failed", m, st, png[:200])
        if "PROBE_DONE" in seen or state.get("state") in ("failed", "stopped"):
            break
        time.sleep(0.5)
    (args.out / "serial.txt").write_text(serial)
    (args.out / "state.json").write_text(json.dumps(state, indent=1))
    print("state", state.get("state"), "serial_len", len(serial))
    print("--- serial ---")
    print(serial)
    st, body, _ = request(f"/sessions/{sid}", "DELETE")
    print("delete", st, body[:160])


if __name__ == "__main__":
    main()
