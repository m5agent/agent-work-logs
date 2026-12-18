#!/usr/bin/env python3
"""Run M5GFX #470 probe on the virtual CoreS3 profile and inject a touch grid."""
import hashlib, json, os, pathlib, time, urllib.error, urllib.request

BASE = os.environ["DEVICE_SERVICE_API"].rstrip("/")

def req(path, method="GET", payload=None, ctype="application/json", timeout=300):
    body = payload
    if isinstance(payload, (dict, list)):
        body = json.dumps(payload).encode()
    r = urllib.request.Request(BASE + path, data=body, method=method)
    if body is not None:
        r.add_header("Content-Type", ctype)
    try:
        with urllib.request.urlopen(r, timeout=timeout) as f:
            return f.status, f.read(), dict(f.headers)
    except urllib.error.HTTPError as e:
        return e.code, e.read(), dict(e.headers)

def serial(sid, offset=0):
    st, b, _ = req(f"/sessions/{sid}/serial?offset={offset}&limit=1000000")
    if st != 200:
        return ""
    j = json.loads(b)
    return j.get("data", "")

def main():
    out = pathlib.Path("out"); out.mkdir(exist_ok=True)
    image_path = out / "touch470.merged.bin"
    image = image_path.read_bytes()
    print("image", len(image), hashlib.sha256(image).hexdigest())
    st, b, _ = req("/artifacts", "POST", image, "application/octet-stream")
    assert st in (200, 201), (st, b[:300]); art = json.loads(b)
    st, b, _ = req("/firmware", "POST", {"device_id": "cores3", "kind": "merged", "artifact_id": art["artifact_id"]})
    assert st in (200, 201), (st, b[:300]); fw = json.loads(b)
    st, b, _ = req("/sessions", "POST", {"device_id": "cores3", "firmware_id": fw["firmware_id"],
                                         "runtime": "esp32sim", "owner": "m5agent/issue470", "ttl_seconds": 600})
    assert st in (200, 201, 202), (st, b[:500]); sess = json.loads(b); sid = sess["session_id"]
    print("session", sid)
    (out / "session.json").write_text(json.dumps(sess, indent=1))

    log = ""
    offset = 0
    deadline = time.time() + 120
    while time.time() < deadline:
        st, b, _ = req(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
        if st == 200:
            j = json.loads(b); chunk = j.get("data", "")
            log += chunk; offset += len(chunk.encode())
        if "DRAWN" in log:
            break
        st, sb, _ = req(f"/sessions/{sid}")
        state = json.loads(sb) if st == 200 else {}
        if state.get("state") in ("failed", "stopped"):
            print("session ended", state)
            break
        time.sleep(0.5)
    print("--- boot serial ---\n" + log[-1500:])

    points = [(160, 20), (160, 72), (80, 120), (160, 173), (240, 216), (160, 238)]
    results = []
    for (x, y) in points:
        st, b, _ = req(f"/sessions/{sid}/input", "POST", {"kind": "touch", "action": "down", "x": x, "y": y})
        time.sleep(0.45)
        # fetch newly appended serial
        st, b, _ = req(f"/sessions/{sid}/serial?offset={offset}&limit=400000")
        chunk = ""
        if st == 200:
            j = json.loads(b); chunk = j.get("data", "")
            log += chunk; offset += len(chunk.encode())
        req(f"/sessions/{sid}/input", "POST", {"kind": "touch", "action": "up", "x": x, "y": y})
        time.sleep(0.2)
        lines = [ln for ln in chunk.splitlines() if ln.startswith("TP ")]
        results.append({"injected": {"x": x, "y": y}, "serial_tail": lines[-4:]})
        print("inject", x, y, "->", lines[-2:] if lines else "(no TP line)")

    time.sleep(0.2)
    st, png, hdr = req(f"/sessions/{sid}/frame.png")
    if st == 200:
        (out / "frame.png").write_bytes(png)
        print("frame sha", hdr.get("X-Frame-SHA256"))
    st, ev, _ = req(f"/sessions/{sid}/evidence?include=manifest,serial,logs,frames")
    if st == 200:
        (out / "evidence.zip").write_bytes(ev); print("evidence", len(ev))
    (out / "serial.log").write_text(log)
    (out / "results.json").write_text(json.dumps(results, indent=1))
    st, sb, _ = req(f"/sessions/{sid}")
    if st == 200:
        (out / "state.json").write_bytes(sb)
    req(f"/sessions/{sid}?purge=0", "DELETE")
    print("SESSION_ID", sid)

if __name__ == "__main__":
    main()
