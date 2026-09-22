#!/usr/bin/env python3
"""UIFlow script runner: accumulate base64 in REPL memory (<=200 char chunks) then exec."""
import base64, json, sys, time, urllib.request

CENTER = "http://CENTER_HOST_PLACEHOLDER:8000"
NODE = "NODE_ID_PLACEHOLDER"
CHUNK = 200

def _post(path, payload):
    req = urllib.request.Request(CENTER + path, data=json.dumps(payload).encode(),
                                 headers={"Content-Type": "application/json"}, method="POST")
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.load(r)

def _get(path):
    with urllib.request.urlopen(CENTER + path, timeout=30) as r:
        return json.load(r)

def once(code, timeout_ms=12000, poll=150):
    resp = _post(f"/api/v1/nodes/{NODE}/commands",
                 {"op": "repl_exec", "args": {"code": code, "timeout_ms": timeout_ms}})
    cid = resp["cmd_id"]
    for _ in range(poll):
        time.sleep(0.4)
        c = _get(f"/api/v1/commands/{cid}")
        if c["state"] in ("done", "failed", "cancelled"):
            return c, (c.get("result") or {})
    return None, {}

def run_retry(code, timeout_ms=12000, attempts=12, quiet=True):
    c = r = {}
    for _ in range(attempts):
        c, r = once(code, timeout_ms)
        err = (c or {}).get("error") or {}
        if c is not None and not (isinstance(err, dict) and err.get("code") == "not_micropython"):
            break
        time.sleep(1.0)
    return c, r

def exec_b64(b64, label="run", timeout_ms=60000):
    n = len(b64)
    c, r = run_retry("_b=''\nprint('INIT_OK')\n")
    if "INIT_OK" not in ((r or {}).get("stdout") or ""):
        print("### init failed", c); return None
    for i in range(0, n, CHUNK):
        ch = b64[i:i+CHUNK]
        code = "c='%s'\nprint('CL',len(c))\n_b+=c\n" % ch
        ok = False
        for _ in range(10):
            c, r = run_retry(code, 12000, attempts=6)
            out = ((r or {}).get("stdout") or "")
            if ("CL %d" % len(ch)) in out:
                ok = True; break
        if not ok:
            print("### chunk %d failed" % (i // CHUNK), c); return None
    final = ("import ubinascii\n"
             "print('ACC',len(_b))\n"
             "if len(_b)==%d:\n"
             " exec(ubinascii.a2b_base64(_b))\n"
             " print('%s_DONE')\n"
             "else: print('LENMISMATCH')\n") % (n, label)
    c, r = run_retry(final, timeout_ms, attempts=3, quiet=False)
    print("###", label, "final state", (c or {}).get("state"), (c or {}).get("error"))
    print(((r or {}).get("stdout") or ""))
    if (r or {}).get("stderr"): print("--- stderr ---"); print(r["stderr"])
    return (c, r)

if __name__ == "__main__":
    raw = open(sys.argv[1], "rb").read()
    exec_b64(base64.b64encode(raw).decode(), sys.argv[2] if len(sys.argv) > 2 else "run")
