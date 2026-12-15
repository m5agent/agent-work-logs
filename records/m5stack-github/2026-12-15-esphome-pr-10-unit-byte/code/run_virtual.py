import hashlib, json, os, re, sys, time
from pathlib import Path
import requests

API = os.environ["DEVICE_SERVICE_API"].rstrip("/")
ROOT = Path(os.environ.get("ESPHOME_BUILD_ROOT", Path.cwd()))
OUT = ROOT / "evidence"
OUT.mkdir(parents=True, exist_ok=True)
ANSI = re.compile(r"\x1b\[[0-9;]*m")

def get(path):
    r = requests.get(f"{API}/{path}", timeout=30); r.raise_for_status(); return r.json()
def post(path, **kw):
    r = requests.post(f"{API}/{path}", timeout=120, **kw)
    if r.status_code >= 400: raise SystemExit(f"POST {path} -> {r.status_code}: {r.text[:1000]}")
    return r.json()

def upload_firmware(name, build_dir):
    bin_path = ROOT / ".esphome/build" / build_dir / "build/firmware.factory.bin"
    fw_bytes = bin_path.read_bytes()
    art = post("artifacts", data=fw_bytes, headers={"Content-Type": "application/octet-stream", "X-Artifact-Name": f"esphome-pr10-{name}.bin"})
    fw = post("firmware", json={"device_id": "cores3", "kind": "merged", "artifact_id": art["artifact_id"]})
    return fw["firmware_id"], hashlib.sha256(fw_bytes).hexdigest()

def one_session(name, firmware_id, unit_id, bitmap, expect_states):
    sess = post("sessions", json={
        "device_id": "cores3", "firmware_id": firmware_id, "runtime": "esp32sim",
        "ttl_seconds": 120, "ready_timeout_seconds": 60,
        "units": [{"id": "u1", "unit_id": unit_id, "port_id": "port-a", "initial": {"state-bitmap": bitmap}}],
    })
    sid = sess["session_id"]
    t0 = time.time()
    s = None
    for _ in range(120):
        s = get(f"sessions/{sid}")
        if s["state"] in ("running", "failed", "stopped"): break
        time.sleep(0.5)
    serial = ""
    readback = None
    states = []
    for _ in range(60):
        serial = get(f"sessions/{sid}/serial?limit=1048576")["data"]
        clean = ANSI.sub("", serial)
        states = [ln.split("STATES=")[1] for ln in clean.splitlines() if "STATES=" in ln]
        rb = [ln for ln in clean.splitlines() if "READBACK " in ln]
        if rb:
            readback = rb[-1].split("READBACK ", 1)[1]
            break
        time.sleep(0.5)
    clean = ANSI.sub("", serial)
    setup_finished = "setup() finished successfully" in clean
    config_block = [ln for ln in clean.splitlines() if "m5_unit_byte" in ln or "Firmware version:" in ln or "LEDs:" in ln or "On color:" in ln or "Off color:" in ln or "Address:" in ln]
    summary = {
        "unit_id": unit_id, "initial_state_bitmap": bitmap,
        "expected_states": expect_states, "observed_states_first": states[0] if states else None,
        "observed_states_last": states[-1] if states else None,
        "states_match": bool(states) and all(x == expect_states for x in states),
        "states_count": len(states), "readback": readback,
        "setup_finished": setup_finished, "config_lines": config_block,
        "session_id": sid, "runtime": "esp32sim", "device_id": "cores3",
        "firmware_sha256": s.get("firmware_sha256"), "elapsed_s": round(time.time()-t0, 1),
    }
    fname = f"state-{bitmap:02X}"
    (OUT / f"{name}-{fname}-serial.log").write_text(serial)
    requests.delete(f"{API}/sessions/{sid}?purge=0", timeout=60)
    print(name, hex(bitmap), "states", summary["observed_states_first"], "match", summary["states_match"],
          "readback", (readback or "")[:80], "setup", setup_finished, "elapsed", summary["elapsed_s"], flush=True)
    return summary

def run_unit(name, build_dir, bitmaps):
    firmware_id, artifact_sha = upload_firmware(name, build_dir)
    rows = [one_session(name, firmware_id, name, bm, exp) for bm, exp in bitmaps]
    result = {"unit_id": name, "firmware_sha256": artifact_sha, "firmware_id": firmware_id, "sessions": rows}
    (OUT / f"{name}-virtual.json").write_text(json.dumps(result, indent=2, ensure_ascii=False))
    return result

if __name__ == "__main__":
    which = sys.argv[1]
    if which == "byteswitch":
        run_unit("byteswitch", "pr10-byteswitch", [(0xA5, "10100101"), (0x00, "00000000"), (0xFF, "11111111")])
    elif which == "bytebutton":
        run_unit("bytebutton", "pr10-bytebutton", [(0x5A, "10100101"), (0xFF, "00000000"), (0x00, "11111111")])
