import hashlib, json, os, sys, time, urllib.request, urllib.error

BASE = os.environ["M5_DEVICE_SERVICE_BASE"].rstrip("/") + "/api/v1"
FW = os.environ["M5_PR19_FW"]
OUT = os.environ.get("M5_PR19_OUT", ".")

def req(method, path, data=None, headers=None, raw=False):
    h = {"Content-Type": "application/json"}
    if headers:
        h.update(headers)
    body = None
    if data is not None:
        body = data if isinstance(data, (bytes, bytearray)) else json.dumps(data).encode()
    r = urllib.request.Request(BASE + path, data=body, method=method, headers=h)
    try:
        with urllib.request.urlopen(r, timeout=60) as resp:
            payload = resp.read()
            if raw:
                return resp.status, payload
            return resp.status, json.loads(payload.decode())
    except urllib.error.HTTPError as err:
        print("HTTP_ERROR", method, path, err.code, err.read().decode(errors="replace"))
        raise

def upload_and_import():
    blob = open(FW, "rb").read()
    sha = hashlib.sha256(blob).hexdigest()
    _, up = req("POST", "/artifact-uploads", {
        "expected_size": len(blob), "expected_sha256": sha,
        "name": "firmware.factory.bin", "content_type": "application/octet-stream",
    })
    off = 0
    while off < len(blob):
        chunk = blob[off:off + 4 * 1024 * 1024]
        csha = hashlib.sha256(chunk).hexdigest()
        _, prog = req("POST", f"/artifact-uploads/{up['upload_id']}/chunks", chunk,
                      {"Content-Type": "application/octet-stream",
                       "X-Chunk-Offset": str(off), "X-Chunk-SHA256": csha})
        off = prog["next_offset"]
    _, art = req("POST", f"/artifact-uploads/{up['upload_id']}/complete")
    _, fw = req("POST", "/firmware/import", {"device_id": "corematrix", "artifact_id": art["artifact_id"]})
    json.dump(fw, open(f"{OUT}/firmware-import.json", "w"), indent=2)
    print("firmware_sha256", sha, "size", len(blob), "firmware_id", fw.get("firmware_id"))
    return fw["firmware_id"]

def run():
    firmware_id = json.load(open(f"{OUT}/firmware-import.json"))["firmware_id"]
    payload = {
        "device_id": "corematrix",
        "runtime": "esp32sim",
        "firmware_id": firmware_id,
        "ttl_seconds": 120,
        "owner": "m5agent-esphome19-review",
    }
    _, sess = req("POST", "/sessions", payload)
    sid = sess["session_id"]
    json.dump(sess, open(f"{OUT}/session-create.json", "w"), indent=2)
    print("session", sid, "state", sess.get("state"))
    markers = ["S0_BEFORE_LEVEL", "S1_STABLE", "S2_STABLE", "S3_DUTY8_STABLE",
               "S4_OFF_STABLE", "S5_REON_STABLE", "S6_HEX_STABLE", "S7_PATTERN_STABLE", "TEST_MARK done"]
    seen = set()
    serial = ""
    offset = 0
    deadline = time.time() + 100
    while time.time() < deadline:
        _, st = req("GET", f"/sessions/{sid}")
        _, ser = req("GET", f"/sessions/{sid}/serial?offset={offset}&limit=131072")
        data = ser.get("data", "")
        offset = ser.get("next_offset", offset + len(data))
        serial += data
        for m in markers:
            if m in serial and m not in seen:
                seen.add(m)
                print("MARKER", m, "at", time.strftime("%H:%M:%S"))
                # wait a short moment for logging/frame stability
                time.sleep(0.3)
                status, png = req("GET", f"/sessions/{sid}/frame.png", raw=True)
                tag = m.split()[0]
                open(f"{OUT}/frame-{tag}.png", "wb").write(png)
                print("FRAME", tag, len(png), "bytes")
        if "TEST_MARK done" in serial:
            break
        if st.get("state") in {"failed", "stopped"}:
            print("SESSION_STATE", st.get("state"), st.get("error"))
            break
        time.sleep(0.3)
    time.sleep(1)
    _, ser = req("GET", f"/sessions/{sid}/serial?offset={offset}&limit=131072")
    serial += ser.get("data", "")
    open(f"{OUT}/serial.log", "w").write(serial)
    _, st = req("GET", f"/sessions/{sid}")
    json.dump(st, open(f"{OUT}/session-final.json", "w"), indent=2)
    _, ev = req("GET", f"/sessions/{sid}/evidence?include=manifest,serial,logs,units", raw=True)
    open(f"{OUT}/evidence.zip", "wb").write(ev)
    _, stop = req("DELETE", f"/sessions/{sid}?purge=0&retain_flash=0")
    print("stopped", stop.get("state"), "serial_bytes", len(serial), "seen", len(seen), sorted(seen))

if __name__ == "__main__":
    if sys.argv[1] == "upload":
        upload_and_import()
    elif sys.argv[1] == "run":
        run()
    elif sys.argv[1] == "both":
        upload_and_import(); run()
