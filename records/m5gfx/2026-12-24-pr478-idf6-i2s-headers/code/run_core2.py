import json, sys, urllib.request, urllib.error, hashlib, time, os

BASE = "http://127.0.0.1:8787/api/v1"

def req(method, path, data=None, headers=None, timeout=120):
    url = BASE + path
    h = headers or {}
    if isinstance(data, (dict, list)):
        data = json.dumps(data).encode()
        h.setdefault("Content-Type", "application/json")
    r = urllib.request.Request(url, data=data, headers=h, method=method)
    try:
        with urllib.request.urlopen(r, timeout=timeout) as resp:
            raw = resp.read()
            ctype = resp.headers.get("Content-Type", "")
            if "json" in ctype:
                return resp.status, json.loads(raw)
            return resp.status, raw
    except urllib.error.HTTPError as e:
        body = e.read()
        try: body = json.loads(body)
        except Exception: body = body.decode(errors="replace")
        raise RuntimeError(f"{method} {path} -> {e.code}: {body}")

def main(device, image, outdir):
    os.makedirs(outdir, exist_ok=True)
    img = open(image, "rb").read()
    sha = hashlib.sha256(img).hexdigest()
    st, art = req("POST", "/artifacts", img, {"Content-Type": "application/octet-stream", "X-Artifact-Name": os.path.basename(image)})
    print("artifact", st, art.get("artifact_id"), art.get("size"))
    st, fw = req("POST", "/firmware", {"device_id": device, "kind": "merged", "artifact_id": art["artifact_id"]})
    print("firmware", st, fw.get("firmware_id"), fw.get("sha256"), fw.get("size"))
    st, sess = req("POST", "/sessions", {"device_id": device, "firmware_id": fw["firmware_id"], "runtime": "esp32sim", "ttl_seconds": 240})
    sid = sess.get("session_id") or sess.get("id")
    print("session", st, sid, sess.get("state"))
    st, w = req("POST", f"/sessions/{sid}/wait", {"timeout_seconds": 90, "ready": {"serial_markers": ["PR478_PROBE_DONE"], "frame_nonblank": True, "frame_min_bytes": 1024, "frame_min_nonblack_pixels": 16, "require_all": True}}, timeout=120)
    print("wait", st, json.dumps(w)[:600])
    st, info = req("GET", f"/sessions/{sid}")
    serialtxt = ""
    next_offset = 0
    for _ in range(10):
        st, chunk = req("GET", f"/sessions/{sid}/serial?offset={next_offset}&limit=65536")
        serialtxt += chunk.get("data", "") if isinstance(chunk, dict) else ""
        no = chunk.get("next_offset") if isinstance(chunk, dict) else None
        if no is None or no == next_offset: break
        next_offset = no
    with open(os.path.join(outdir, "serial.txt"), "w") as f: f.write(serialtxt)
    st, fr = req("GET", f"/sessions/{sid}/frame.png?max_age_ms=0", timeout=120)
    with open(os.path.join(outdir, "frame.png"), "wb") as f: f.write(fr)
    fsha = hashlib.sha256(fr).hexdigest()
    png_info = {}
    try:
        import struct
        w_, h_ = struct.unpack(">II", fr[16:24])
        png_info = {"width": w_, "height": h_}
    except Exception: pass
    summary = {
        "device_id": device,
        "runtime": "esp32sim",
        "artifact_id": art["artifact_id"],
        "artifact_sha256": art["artifact_id"],
        "firmware_id": fw.get("firmware_id"),
        "firmware_sha256": fw.get("sha256"),
        "firmware_size": fw.get("size"),
        "session_id": sid,
        "session_state": info.get("state"),
        "frame_sha256": fsha,
        "frame_bytes": len(fr),
        "frame_png": png_info,
        "serial": serialtxt,
    }
    with open(os.path.join(outdir, "summary.json"), "w") as f: json.dump(summary, f, indent=2)
    open(os.path.join(outdir, "session.json"), "w").write(json.dumps(info, indent=2))
    print("frame", len(fr), fsha, png_info)
    print("serial tail:", serialtxt[-1200:])
    # stop session, retain history
    try:
        st, stop = req("DELETE", f"/sessions/{sid}?purge=0&retain_flash=0")
        print("stop", st, str(stop)[:200])
    except Exception as e:
        print("stop error", e)

if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], sys.argv[3])
