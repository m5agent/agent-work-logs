import hashlib, json, os, sys, time, urllib.request, urllib.error, zipfile

BASE = os.environ["M5_DEVICE_SERVICE_BASE"].rstrip("/") + "/api/v1"
FW = ".esphome/build/enc8-pr16-probe/build/firmware.factory.bin"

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
    json.dump(up, open("upload-create.json", "w"), indent=2)
    off = 0
    while off < len(blob):
        chunk = blob[off:off + 4 * 1024 * 1024]
        csha = hashlib.sha256(chunk).hexdigest()
        _, prog = req("POST", f"/artifact-uploads/{up['upload_id']}/chunks", chunk,
                      {"Content-Type": "application/octet-stream",
                       "X-Chunk-Offset": str(off), "X-Chunk-SHA256": csha})
        off = prog["next_offset"]
    _, art = req("POST", f"/artifact-uploads/{up['upload_id']}/complete")
    json.dump(art, open("artifact.json", "w"), indent=2)
    _, fw = req("POST", "/firmware/import", {"device_id": "cores3", "artifact_id": art["artifact_id"]})
    json.dump(fw, open("firmware.json", "w"), indent=2)
    print("firmware_sha256", sha, "firmware_id", fw.get("firmware_id"))
    return fw["firmware_id"]

def run(name, initial):
    firmware_id = json.load(open("firmware.json"))["firmware_id"]
    payload = {
        "device_id": "cores3",
        "runtime": "esp32sim",
        "firmware_id": firmware_id,
        "ttl_seconds": 120,
        "owner": "m5agent-esphome16-review",
        "units": [{"id": "enc", "unit_id": "8encoder", "port_id": "port-a", "initial": initial}],
    }
    _, sess = req("POST", "/sessions", payload)
    sid = sess["session_id"]
    print("session", name, sid, "http ok state", sess.get("state"))
    json.dump(sess, open(f"{name}-session-create.json", "w"), indent=2)
    deadline = time.time() + 60
    serial = ""
    while time.time() < deadline:
        _, st = req("GET", f"/sessions/{sid}")
        _, ser = req("GET", f"/sessions/{sid}/serial?offset=0&limit=131072")
        serial = ser.get("data", "")
        if st.get("state") == "running" and "TEST_MARK write_done" in serial and serial.count("REG_READBACK") >= 2:
            break
        time.sleep(1.5)
    time.sleep(2)
    _, ser = req("GET", f"/sessions/{sid}/serial?offset=0&limit=131072")
    serial = ser.get("data", "")
    open(f"{name}-serial.txt", "w").write(serial)
    _, units = req("GET", f"/sessions/{sid}/units")
    json.dump(units, open(f"{name}-units.json", "w"), indent=2)
    _, st = req("GET", f"/sessions/{sid}")
    json.dump(st, open(f"{name}-final.json", "w"), indent=2)
    status, z = req("GET", f"/sessions/{sid}/evidence?include=manifest,serial,logs,units", raw=True)
    open(f"{name}-evidence.zip", "wb").write(z)
    _, stop = req("DELETE", f"/sessions/{sid}?purge=0&retain_flash=0")
    print("stopped", name, stop.get("state"), "serial_bytes", st.get("serial_bytes"), "state", st.get("state"))
    return sid

if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "upload":
        upload_and_import()
    elif len(sys.argv) > 1 and sys.argv[1] == "run":
        run(sys.argv[2], json.loads(sys.argv[3]))
    elif len(sys.argv) > 1 and sys.argv[1] == "both":
        upload_and_import()
        a = {"counters": [1000, -1000, 2147483647, -2147483648, 0, 5, -5, 100],
             "pressed": [True, False, True, False, True, False, True, False], "switch-on": True}
        b = {"counters": [1000, -1000, 2147483647, -2147483648, 0, 5, -5, 100],
             "pressed": [False, True, False, True, False, True, False, True], "switch-on": False}
        run("sessionA", a)
        run("sessionB", b)
