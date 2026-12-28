import json, os, sys, time, urllib.request, urllib.error

BASE = os.environ["M5_DEVICE_SERVICE_BASE"].rstrip("/") + "/api/v1"
def req(method, path, data=None, headers=None):
    h = {"Content-Type": "application/json"}
    if headers: h.update(headers)
    body = None
    if data is not None:
        body = data if isinstance(data, bytes) else json.dumps(data).encode()
    r = urllib.request.Request(BASE + path, data=body, method=method, headers=h)
    with urllib.request.urlopen(r, timeout=30) as resp:
        return resp.status, json.loads(resp.read().decode())

name = sys.argv[1]
initial = json.loads(sys.argv[2])
firmware_id = os.environ.get("M5_FIRMWARE_ID") or json.load(open("firmware.json"))["firmware_id"]
payload = {
    "device_id": "atoms3r", "firmware_id": firmware_id, "ttl_seconds": 120,
    "owner": "m5agent-esphome15-review", "network": None,
    "units": [{"id": "ain", "unit_id": "ain4-20ma", "port_id": "custom", "initial": initial}],
}
status, sess = req("POST", "/sessions", payload)
sid = sess["session_id"]
print("session", sid, "http", status, "state", sess.get("state"))
json.dump(sess, open(f"{name}-session-create.json", "w"), indent=2)

def get_serial():
    _, d = req("GET", f"/sessions/{sid}/serial?offset=0&limit=65536")
    return d.get("data", "")

deadline = time.time() + 40
data = ""
while time.time() < deadline:
    _, st = req("GET", f"/sessions/{sid}")
    data = get_serial()
    if st.get("state") == "running" and "calibrate_done" in data and "cal_raw=1200" in data:
        break
    time.sleep(2)
# one more sample after calibration resumed
time.sleep(3)
data = get_serial()
open(f"{name}-serial.txt", "w").write(data)
_, units = req("GET", f"/sessions/{sid}/units")
json.dump(units, open(f"{name}-units.json", "w"), indent=2)
_, st = req("GET", f"/sessions/{sid}")
json.dump(st, open(f"{name}-session-final.json", "w"), indent=2)
# evidence zip
r = urllib.request.Request(BASE + f"/sessions/{sid}/evidence?include=manifest,serial,logs,units")
with urllib.request.urlopen(r, timeout=30) as resp:
    open(f"{name}-evidence.zip", "wb").write(resp.read())
# stop
_, stop = req("DELETE", f"/sessions/{sid}?purge=0&retain_flash=0")
print("stopped", stop.get("state"), "serial_bytes", st.get("serial_bytes"))
