#!/usr/bin/env python3
import argparse, hashlib, json, os, pathlib, time, urllib.error, urllib.request
BASE = os.environ.get("DEVICE_SERVICE_API")
if not BASE:
    raise SystemExit("set DEVICE_SERVICE_API to the local Device Service /api/v1 endpoint")
BASE = BASE.rstrip("/")

def request(path, method="GET", payload=None, content_type="application/json", timeout=180):
    body = payload if not isinstance(payload, (dict, list)) else json.dumps(payload).encode()
    req = urllib.request.Request(BASE + path, data=body, method=method)
    if body is not None:
        req.add_header("Content-Type", content_type)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, r.read(), dict(r.headers)
    except urllib.error.HTTPError as e:
        return e.code, e.read(), dict(e.headers)

ap = argparse.ArgumentParser()
ap.add_argument("--device", default="stopwatch")
ap.add_argument("--image", type=pathlib.Path, required=True)
ap.add_argument("--out", type=pathlib.Path, required=True)
ap.add_argument("--owner", default="m5agent/m5gfx-pr-467")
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
payload = {"device_id": args.device, "firmware_id": fw["firmware_id"], "runtime": "esp32sim", "owner": args.owner, "ttl_seconds": 300}
st, body, _ = request("/sessions", "POST", payload)
assert st in (200, 201, 202), (st, body[:500])
sess = json.loads(body)
sid = sess["session_id"]
print("session_id", sid)
(args.out / "session.json").write_text(json.dumps(sess, indent=1))
serial = ""
offset = 0
state = {}
deadline = time.time() + 180
frame_done = False
while time.time() < deadline:
    st, sb, _ = request(f"/sessions/{sid}")
    state = json.loads(sb) if st == 200 else {}
    st, xb, _ = request(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
    if st == 200:
        j = json.loads(xb)
        chunk = j.get("data", "")
        serial += chunk
        offset += len(chunk.encode())
    if "DRAWN" in serial and not frame_done:
        time.sleep(1.0)
        st, png, _ = request(f"/sessions/{sid}/frame.png")
        if st == 200:
            (args.out / "frame.png").write_bytes(png)
            print("captured frame", len(png))
        frame_done = True
        break
    if state.get("state") in ("failed", "stopped"):
        break
    time.sleep(0.3)
(args.out / "serial.txt").write_text(serial)
(args.out / "state.json").write_text(json.dumps(state, indent=1))
print("state", state.get("state"))
print("--- serial tail ---")
print(serial[-4000:])
st, body, _ = request(f"/sessions/{sid}", "DELETE")
print("delete", st, body[:200])
