#!/usr/bin/env python3
import argparse, hashlib, json, os, pathlib, time, urllib.error, urllib.request
BASE = os.environ.get("DEVICE_SERVICE_API")
if not BASE:
    raise SystemExit("set DEVICE_SERVICE_API to the local Device Service /api/v1 endpoint")
BASE = BASE.rstrip("/")

def request(path, method="GET", payload=None, content_type="application/json", timeout=180):
    body = payload if not isinstance(payload, (dict, list)) or not isinstance(payload, (bytes, bytearray)) else None
    if isinstance(payload, (dict, list)):
        body = json.dumps(payload).encode()
    elif isinstance(payload, (bytes, bytearray)):
        body = bytes(payload)
    req = urllib.request.Request(BASE + path, data=body, method=method)
    if body is not None:
        req.add_header("Content-Type", content_type)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, r.read(), dict(r.headers)
    except urllib.error.HTTPError as e:
        return e.code, e.read(), dict(e.headers)

ap = argparse.ArgumentParser()
ap.add_argument("--device", default="cores3")
ap.add_argument("--image", type=pathlib.Path, required=True)
ap.add_argument("--out", type=pathlib.Path, required=True)
ap.add_argument("--owner", default="m5agent/m5gfx-pr-469")
ap.add_argument("--timeout", type=int, default=140)
ap.add_argument("--markers", default="CASE_A_80,CASE_B_40,CASE_C_80_clip,CASE_D_40_clip,CASE_E_80_mixed,CASE_F_40_mixed,CASE_G_queue_raise")
args = ap.parse_args()
args.out.mkdir(parents=True, exist_ok=True)
image = args.image.read_bytes()
print("firmware sha256", hashlib.sha256(image).hexdigest(), "size", len(image))
st, body, _ = request("/artifacts", "POST", image, "application/octet-stream")
assert st in (200, 201), (st, body[:300])
art = json.loads(body)
st, body, _ = request("/firmware", "POST", {"device_id": args.device, "kind": "merged", "artifact_id": art["artifact_id"]})
assert st in (200, 201), (st, body[:300])
fw = json.loads(body)
print("firmware_id", fw.get("firmware_id"))
payload = {"device_id": args.device, "firmware_id": fw["firmware_id"], "runtime": "esp32sim", "owner": args.owner, "ttl_seconds": 300}
st, body, _ = request("/sessions", "POST", payload)
assert st in (200, 201, 202), (st, body[:500])
sess = json.loads(body)
sid = sess["session_id"]
print("session_id", sid)
(args.out / "session.json").write_text(json.dumps(sess, indent=1))
markers = args.markers.split(",")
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
        j = json.loads(xb)
        chunk = j.get("data", "")
        serial += chunk
        offset += len(chunk.encode())
    for m in markers:
        if m not in seen and any(ln.strip() == m for ln in serial.splitlines()):
            seen.add(m)
            time.sleep(0.25)
            st, png, _ = request(f"/sessions/{sid}/frame.png")
            if st == 200:
                (args.out / f"frame_{m}.png").write_bytes(png)
                print("captured", m, len(png))
            else:
                print("frame failed", m, st, png[:200])
    if "PROBE_DONE" in serial and len(seen) == len(markers):
        time.sleep(0.5)
        st, png, _ = request(f"/sessions/{sid}/frame.png")
        if st == 200:
            (args.out / "frame_done.png").write_bytes(png)
        break
    if state.get("state") in ("failed", "stopped"):
        print("session state", state.get("state"), state.get("error"))
        break
    time.sleep(0.2)
(args.out / "serial.txt").write_text(serial)
(args.out / "state.json").write_text(json.dumps(state, indent=1))
print("state", state.get("state"), "serial_len", len(serial))
print("--- serial ---")
print(serial)
st, body, _ = request(f"/sessions/{sid}", "DELETE")
print("delete", st, body[:160])
