#!/usr/bin/env python3
"""Repro #462: lift the finger strictly inside an 8 s busy window on virtual PaperS3."""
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

class Reader:
    def __init__(self, sid):
        self.sid = sid
        self.off = 0
        self.text = ""
    def poll(self):
        st, b, _ = req(f"/sessions/{self.sid}/serial?offset={self.off}&limit=200000")
        if st == 200:
            j = json.loads(b)
            self.text += j.get("data", "")
            self.off = j.get("next_offset", self.off)
        return self.text
    def wait(self, needle, timeout, start=0):
        t0 = time.time()
        while time.time() - t0 < timeout:
            self.poll()
            if needle in self.text[start:]:
                return True
            time.sleep(0.05)
        return False

def main():
    out = pathlib.Path("out")
    image = pathlib.Path("out/gt911_stuck.ino.merged.bin").read_bytes()
    print("image", len(image), hashlib.sha256(image).hexdigest())
    st, b, _ = req("/artifacts", "POST", image, "application/octet-stream")
    art = json.loads(b)
    st, b, _ = req("/firmware", "POST", {"device_id": "papers3", "kind": "merged", "artifact_id": art["artifact_id"]})
    print("firmware", st); fw = json.loads(b)
    st, b, _ = req("/sessions", "POST", {"device_id": "papers3", "firmware_id": fw["firmware_id"],
                                         "runtime": "esp32sim", "owner": "m5agent/issue462", "ttl_seconds": 900})
    print("session", st); sess = json.loads(b); sid = sess["session_id"]
    r = Reader(sid)

    boot = r.wait("REPRO_START", 120)
    print("boot", boot)

    print("down", req(f"/sessions/{sid}/input", "POST", {"kind": "touch", "action": "down", "x": 270, "y": 480})[0])
    pressed = r.wait("EV wasPressed", 8)
    print("wasPressed", pressed)
    time.sleep(0.5)
    st, rb, _ = req(f"/sessions/{sid}/input", "POST", {"kind": "touch", "action": "up", "x": 270, "y": 480})
    print("up", st)
    time.sleep(0.2)
    r.poll()
    inside = "EV busy_end" not in r.text
    print("lift-inside-busy-window:", inside)

    ended = r.wait("EV busy_end", 40)
    print("busy_end", ended)
    time.sleep(1.8)
    r.poll()

    # second tap: a stale latched point would suppress wasPressed
    req(f"/sessions/{sid}/input", "POST", {"kind": "touch", "action": "down", "x": 300, "y": 500})
    time.sleep(0.2)
    req(f"/sessions/{sid}/input", "POST", {"kind": "touch", "action": "up", "x": 300, "y": 500})
    time.sleep(2.0)
    r.poll()

    (out / "serial3.log").write_text(r.text)
    lines = r.text.splitlines()
    idx = next((i for i, l in enumerate(lines) if "EV busy_end" in l), 0)
    print("--- busy_end neighbourhood ---")
    print("\n".join(lines[max(0, idx-4): idx+40]))
    print("--- tail ---")
    print("\n".join(lines[-25:]))
    print("wasPressed events", r.text.count("EV wasPressed"))

    st, png, hdr = req(f"/sessions/{sid}/frame.png")
    if st == 200:
        (out / "frame3.png").write_bytes(png)
    st, ev, _ = req(f"/sessions/{sid}/evidence?include=manifest,serial,logs,frames")
    if st == 200:
        (out / "evidence3.zip").write_bytes(ev)
    req(f"/sessions/{sid}?purge=0", "DELETE")
    print("SESSION_ID", sid)

if __name__ == "__main__":
    main()
