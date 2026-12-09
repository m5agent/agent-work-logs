import json, time, urllib.request, sys, hashlib, os

TOK = open("/Users/m5agent/Library/Application Support/m5agent/firmware-review-device-service/control.token").read().strip()
BASE = "http://127.0.0.1:18853"

def http(path, method="GET", data=None, ctype=None):
    r = urllib.request.Request(BASE + path, method=method, data=data)
    r.add_header("Authorization", "Bearer " + TOK)
    if ctype:
        r.add_header("Content-Type", ctype)
    with urllib.request.urlopen(r, timeout=120) as resp:
        return resp, resp.read()

def jreq(path, method="GET", obj=None):
    data = json.dumps(obj).encode() if obj is not None else None
    _, body = http(path, method, data, "application/json" if data is not None else None)
    return json.loads(body.decode())

def audio_obs(sid):
    try:
        resp, body = http(f"/api/v1/sessions/{sid}/audio.pcm?offset=0&limit=1")
        return {"observed": int(resp.headers.get("X-Audio-Observed-Bytes", "0")),
                "rate": resp.headers.get("X-Sample-Rate"),
                "id": resp.headers.get("X-Audio-Recording-ID")}
    except Exception as e:
        return {"error": str(e)}

def audio_fetch(sid, off, lim):
    resp, body = http(f"/api/v1/sessions/{sid}/audio.pcm?offset={off}&limit={lim}")
    return body, {k: resp.headers.get(k) for k in
                  ("X-Audio-Next-Offset", "X-Audio-Observed-Bytes", "X-Sample-Rate", "X-Audio-Recording-ID", "Content-Type")}

def run(image_path, device, label, markers, capture):
    image = open(image_path, "rb").read()
    sha = hashlib.sha256(image).hexdigest()
    r = urllib.request.Request(BASE + "/api/v1/artifacts", method="POST", data=image)
    r.add_header("Authorization", "Bearer " + TOK)
    r.add_header("Content-Type", "application/octet-stream")
    r.add_header("X-Artifact-Name", label + ".bin")
    with urllib.request.urlopen(r, timeout=180) as resp:
        aid = json.loads(resp.read().decode())["artifact_id"]
    fw = jreq("/api/v1/firmware", "POST", {"device_id": device, "kind": "merged", "artifact_id": aid})
    sess = jreq("/api/v1/sessions", "POST", {"device_id": device, "firmware_id": fw["firmware_id"], "ttl_seconds": 300})
    sid = sess["session_id"]
    print(f"[{label}] session={sid} sha256={sha}")

    state = None
    for _ in range(120):
        state = jreq(f"/api/v1/sessions/{sid}")["state"]
        if state in ("running", "stopped", "failed"):
            break
        time.sleep(0.5)
    print(f"[{label}] state={state}")

    serial = ""
    off = 0
    marks = {}
    recv = {}
    deadline = time.time() + 120
    while time.time() < deadline:
        d = jreq(f"/api/v1/sessions/{sid}/serial?offset={off}&limit=65536")
        chunk = d.get("data", "")
        if chunk:
            serial += chunk
            off = d["next_offset"]
            sys.stdout.write(chunk)
            sys.stdout.flush()
            for line in chunk.splitlines():
                if line.startswith("BUZZER6"):
                    recv[line] = round(time.monotonic(), 3)
                    print(f"[{label}] recv {line} host={recv[line]}")
            for m in markers:
                if m in serial and m not in marks:
                    marks[m] = audio_obs(sid)
                    print(f"[{label}] mark {m} -> {marks[m]}")
        if "RESULT" in serial:
            break
        time.sleep(0.15)

    pcm_meta = {}
    if capture and marks:
        first = marks.get("BUZZER4 PUB_BEGIN", {}).get("observed", 0)
        last = marks.get("BUZZER4 AFTER_END", {}).get("observed", 0)
        if last > first:
            body, meta = audio_fetch(sid, first, min(last - first, 524288))
            open(f"/tmp/pr454-r2/{label}.pcm", "wb").write(body)
            pcm_meta = {"bytes": len(body), "off": first, "end": last, "meta": meta}
            print(f"[{label}] pcm bytes={len(body)} meta={meta}")

    open(f"/tmp/pr454-r2/{label}-serial.txt", "w").write(serial)
    json.dump({"marks": marks, "pcm": pcm_meta, "recv": recv, "sha256": sha}, open(f"/tmp/pr454-r2/{label}-marks.json", "w"), indent=1)
    jreq(f"/api/v1/sessions/{sid}/stop", "POST", {"purge": 0, "retain_flash": 0})
    print(f"[{label}] stopped")
    return marks

if __name__ == "__main__":
    job = sys.argv[1]
    if job == "timing":
        run("/tmp/pr454-r2/build-timing/Timing.ino.merged.bin", "cardputer-adv", "timing3",
            ["BUZZER3 RESULT"], False)
    elif job == "mix":
        run("/tmp/pr454-r2/build-mix/Mix.ino.merged.bin", "cardputer-adv", "mix5",
            ["BUZZER4 PUB_BEGIN", "BUZZER4 MIX_BEGIN", "BUZZER4 MIX_END", "BUZZER4 AFTER_END", "BUZZER4 RESULT"], True)
    elif job == "control":
        run("/tmp/pr454-r2/build-control/Control.ino.merged.bin", "cardputer-adv", "control6",
            ["BUZZER6 RESULT"], False)
    elif job == "external-old":
        run("/tmp/pr454-r2/build-ext-old/External.ino.merged.bin", "core2", "ext5-old",
            ["BUZZER5 RESULT"], False)
    elif job == "external":
        run("/tmp/pr454-r2/build-ext/External.ino.merged.bin", "core2", "ext5",
            ["BUZZER5 RESULT"], False)
