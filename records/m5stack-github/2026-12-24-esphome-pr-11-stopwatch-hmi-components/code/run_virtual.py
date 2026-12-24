import hashlib, json, time, re, sys
from pathlib import Path
import requests
import os
API=os.environ["DEVICE_SERVICE_API"].rstrip("/")
OUT=Path(os.environ.get("EVIDENCE_DIR", "evidence")); OUT.mkdir(exist_ok=True)
BIN=Path(os.environ.get("STOPWATCH_BIN", "examples/hmi/.esphome/build/m5-stopwatch/build/firmware.factory.bin"))
ANSI=re.compile(r"\x1b\[[0-9;]*m")
def get(p, **kw):
    r=requests.get(f"{API}/{p}", timeout=60, **kw); r.raise_for_status(); return r
def post(p, **kw):
    r=requests.post(f"{API}/{p}", timeout=120, **kw)
    if r.status_code>=400: raise SystemExit(f"POST {p} -> {r.status_code}: {r.text[:1000]}")
    return r.json()
fw_bytes=BIN.read_bytes(); sha=hashlib.sha256(fw_bytes).hexdigest()
art=post("artifacts", data=fw_bytes, headers={"Content-Type":"application/octet-stream","X-Artifact-Name":"esphome-pr11-stopwatch.bin"})
fw=post("firmware", json={"device_id":"stopwatch","kind":"merged","artifact_id":art["artifact_id"]})
fid=fw["firmware_id"]
print("firmware_id",fid,"sha",sha, flush=True)
sess=post("sessions", json={"device_id":"stopwatch","firmware_id":fid,"runtime":"esp32sim",
    "ttl_seconds":240,"ready_timeout_seconds":120})
sid=sess["session_id"]; print("session",sid, flush=True)
for _ in range(240):
    s=get(f"sessions/{sid}").json()
    if s["state"] in ("running","failed","stopped"): break
    time.sleep(0.5)
print("state",s.get("state"),{k:s.get(k) for k in ("error","setup_finished","serial_bytes","firmware_sha256")}, flush=True)
# wait for setup finished
serial=""
for _ in range(120):
    serial=get(f"sessions/{sid}/serial?limit=1048576").json()["data"]
    if "setup() finished successfully" in ANSI.sub("", serial): break
    time.sleep(0.5)
clean=ANSI.sub("", serial)
(OUT/"serial-boot.log").write_text(clean)
print("setup_finished", "setup() finished successfully" in clean, "bytes", len(serial), flush=True)
print("\n".join(clean.splitlines()[-25:]), flush=True)
time.sleep(2)
r=get(f"sessions/{sid}/frame.png?max_age_ms=0&orient=panel")
(OUT/"frame-launcher.png").write_bytes(r.content)
print("launcher frame", len(r.content), hashlib.sha256(r.content).hexdigest(), flush=True)
# right arrow tap
for label,x,y in [("music",431,233)]:
    r=requests.post(f"{API}/sessions/{sid}/input", json={"kind":"touch","x":x,"y":y,"settle_seconds":1.5}, timeout=60)
    print("input",label,r.status_code,r.text[:300], flush=True)
    time.sleep(1)
    r=get(f"sessions/{sid}/frame.png?max_age_ms=0&orient=panel")
    (OUT/f"frame-{label}.png").write_bytes(r.content)
    print(label,"frame",len(r.content),hashlib.sha256(r.content).hexdigest(), flush=True)
# center tap (HA Bot)
r=requests.post(f"{API}/sessions/{sid}/input", json={"kind":"touch","x":233,"y":233,"settle_seconds":2.0}, timeout=60)
print("input center",r.status_code,r.text[:300], flush=True)
time.sleep(1)
r=get(f"sessions/{sid}/frame.png?max_age_ms=0&orient=panel")
(OUT/"frame-ha-bot.png").write_bytes(r.content)
print("ha frame",len(r.content),hashlib.sha256(r.content).hexdigest(), flush=True)
serial=get(f"sessions/{sid}/serial?limit=1048576").json()["data"]
(OUT/"serial-final.log").write_text(ANSI.sub("",serial))
print("final serial bytes",len(serial), flush=True)
print("STOP", requests.delete(f"{API}/sessions/{sid}?purge=0", timeout=60).status_code, flush=True)
