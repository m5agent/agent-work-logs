"""Check original UIFlow images on an isolated Device Service, Python 3.12+."""

import base64
import io
import json
import os
import secrets
import sys
import time
import traceback
import zipfile
from concurrent.futures import ThreadPoolExecutor, as_completed
from datetime import datetime, timezone
from pathlib import Path

from transport import Fault, Service, dump, hashof, require

os.umask(0o077)
D = Path(os.environ["PRIVATE_OUTPUT"]).resolve()
D.mkdir(mode=0o700, parents=True, exist_ok=True)
prior = json.loads(Path(os.environ["MATRIX_SUMMARY"]).read_text())
src = Path(os.environ["ESP_EMULATOR_CHECKOUT"])
rt = json.loads((src / "scripts/esp32sim-runtime.lock.json").read_text())
new = json.loads(Path(os.environ["ESP_RUNTIME_JSON"]).read_text())
channels = {
    "console": "serial.log",
    "uart0": "uart0.log",
    "usb-serial-jtag": "usb-serial-jtag.log",
    "usb-cdc": "usb-cdc.log",
}


def now():
    return datetime.now(timezone.utc).isoformat(timespec="seconds")


def safe(e):
    return (
        str(e)
        if isinstance(e, Fault)
        else type(e).__name__
        + "@"
        + str(traceback.extract_tb(e.__traceback__)[-1].lineno)
    )


def wifi(q):
    def walk(x):
        for k, d in x.items():
            if "children" in d:
                if "wifi" in k.lower():
                    return {
                        a.replace("-", "_"): v.get("value")
                        for a, v in d["children"].items()
                        if a.replace("-", "_") in prior["wifi_columns"]
                    }
                ans = walk(d["children"])
                if ans:
                    return ans
        return {}

    return walk(q["nodes"])


def trial(dev, mode, api, folder, wait, host_timeout=120):
    p = folder / dev
    p.mkdir()
    meta = prior["devices"][dev]
    ch = meta["channel"]
    d = {
        "device": dev,
        "mode": mode,
        "start": now(),
        "status": "FAIL",
        "settle": wait,
        "channel": ch,
    }
    d["host_timeout"] = host_timeout
    stage = "image"
    route = None
    cmd = []
    marks = []
    prev = 0
    nonce = secrets.token_hex(4)
    sources = {k: v.replace("_N", "_" + nonce) for k, v in prior["sources"].items()}
    if dev == "tab5":
        sources["link"] = (
            'import network\nprint("GUEST_STA", network.WLAN(network.STA_IF).isconnected())\n'
        )

    def egress(s):
        o = s["cloud_egress"]
        if o.get("state") == "denied":
            return o["reason"]
        return o.get("state")

    def save():
        dump(p / "result.json", d)

    def get(path="", *a, **kw):
        return api.req(route + path, *a, **kw)

    def live(s):
        for i in range(10):
            require(s["state"] == "running", "guest_stopped")
            if s.get("reset_count") is not None:
                break
            d["progress_retry"] = d.get("progress_retry", 0) + 1
            time.sleep(0.7)
            s.update(get())
        require(s.get("reset_count") is not None, "no_progress")
        require(s["reset_count"] == 0, "guest_reset")
        c = s["workbench_console"]
        require(
            c["channel"] == ch and c["writable"] and c["programmable"], "capability"
        )
        return c

    def output():
        raw = b""
        epoch = None
        for j in range(32):
            r = get(
                "/serial?channel="
                + ch
                + "&offset="
                + str(len(raw))
                + "&limit=65536&raw=1"
            )
            require(
                r["offset"] == len(raw)
                and r["channel"] == ch
                and (epoch is None or r["serial_epoch"] == epoch),
                "cursor",
            )
            require(r["next_offset"] == len(raw) + r["bytes"], "serial_offset")
            epoch = r["serial_epoch"]
            part = base64.b64decode(r["data_base64"])
            require(len(part) == r["bytes"], "bytes")
            raw += part
            if len(part) < 65536:
                break
        return raw

    def issue(action, key=None, eid=None):
        req = {"action": action}
        data = sources[key] if key else ""
        if key:
            req["source" if action == "run" else "text"] = data
        if eid:
            req["execution_id"] = eid
        r = get("/console", req)["workbench_console"]
        cmd.append(
            (
                action,
                len((eid if action == "interrupt" else data).encode()),
                hashof(data) if action == "run" else None,
            )
        )
        return r

    def finish(marker, start=0, idle=True):
        nonlocal prev
        end = time.monotonic() + 35
        while time.monotonic() < end:
            c = live(get())
            if c["state"] == "error":
                raise Fault("console_error")
            b = output()
            pos = b.find(marker, max(start, prev))
            if (
                pos != -1
                and c["connected"]
                and c["state"] == ("idle" if idle else "running")
            ):
                if idle:
                    marks.append((marker, pos))
                prev = pos + len(marker)
                return c
            time.sleep(0.25)
        raise Fault("timeout")

    try:
        image = (src / "platform/.cache/firmware" / dev / "uiflow2.bin").read_bytes()
        require(hashof(image) == meta["image_sha256"], "image")
        cfg = {
            "device_id": dev,
            "runtime": "esp32sim",
            "ttl_seconds": 400,
            "idempotency_key": "confirm-" + secrets.token_hex(15),
        }
        if mode == "stock":
            cfg["stock_uiflow_sha256"] = meta["image_sha256"]
        elif mode == "cloud":
            cfg["uiflow_startup"] = {
                "mode": "cloud",
                "reference_sha256": meta["image_sha256"],
            }
        elif mode == "upload":
            stage = "upload"
            a = api.req("artifacts", image)
            require(a["sha256"] == meta["image_sha256"], "upload")
            f = api.req(
                "firmware/import", {"artifact_id": a["artifact_id"], "device_id": dev}
            )
            d["imported"] = f["sha256"]
            require(
                d["imported"]
                == meta.get("session_image_sha256", meta["padded_sha256"]),
                "imported_image",
            )
            cfg["firmware_id"] = f["firmware_id"]
        else:
            raise Fault("unknown_mode")
        stage = "start"
        s = api.req("sessions", cfg)
        route = "sessions/" + s["session_id"]
        dump(p / "start.json", s)
        d["session_sha256"] = hashof(s["session_id"])
        stage = "boot"
        end = time.monotonic() + 65
        while (
            s["state"] not in ("running", "failed", "stopped")
            and time.monotonic() < end
        ):
            time.sleep(0.4)
            s = get()
        live(s)
        require(s["device_id"] == dev and s["runtime"] == "esp32sim", "device_runtime")
        if mode == "cloud":
            require(s["uiflow_startup"]["mode"] == "cloud", "cloud")
            d["cloud"] = True
        d["flash"] = s["firmware_sha256"]
        ident = s["runtime_identity"]
        require(
            d["flash"] == meta.get("session_image_sha256", meta["padded_sha256"]),
            "flash",
        )
        require(
            ident["board"] == meta["board"]
            and ident["commit"] == rt["commit"]
            and ident["service_patch_sha256"] == rt["service_patch_sha256"]
            and ident["binary_sha256"]
            == new["p4_binary_sha256" if dev == "tab5" else "binary_sha256"]
            and ident["rom_sha256"] == prior["runtimes"][meta["runtime"]]["rom_sha256"],
            "identity",
        )
        save()
        stage = "warmup"
        end = time.monotonic() + host_timeout
        while (
            time.monotonic() < end
            and (s.get("guest_progress") or {}).get("virtual_time_ns", 0) < wait * 10**9
        ):
            time.sleep(0.75)
            s = get()
            live(s)
        dump(p / "before.json", s)
        d["virtual_before_ns"] = s["guest_progress"]["virtual_time_ns"]
        d["network"] = s["network"]["mode"]
        d["egress"] = egress(s)
        require(
            d["network"] == meta["network"] and d["egress"] == meta["egress"], "egress"
        )
        q = get("/qom-snapshot", {})
        dump(p / "qom.json", q)
        d["pre_wifi"] = wifi(q)
        if dev == "cores3":
            (p / "pairing-private.png").write_bytes(
                get("/frame.png?max_age_ms=0", binary=True)
            )
        save()
        stage = "open"
        if ch == "usb-cdc":
            end = time.monotonic() + 24
            while True:
                try:
                    require(issue("open")["connected"], "open")
                    break
                except Fault:
                    if time.monotonic() >= end:
                        raise
                    time.sleep(0.6)
        stage = "run"
        c = issue("run", "run")
        finish(f"MPY_{nonce} 42".encode(), c["serial_offset"])
        stage = "write"
        off = len(output())
        issue("write", "write")
        finish(f"SERIAL_{nonce} 43".encode(), off)
        stage = "loop"
        c = issue("run", "loop")
        require(c["state"] == "running", "loop")
        time.sleep(0.55)
        stage = "interrupt"
        issue("interrupt", eid=c["execution_id"])
        finish(b"KeyboardInterrupt", c["serial_offset"])
        stage = "resume"
        c = issue("run", "resume")
        finish(b"RESUMED 45", c["serial_offset"])
        stage = "input"
        c = issue("run", "input")
        finish(b"WAITING", c["serial_offset"], False)
        stage = "stdin"
        issue("write", "stdin", c["execution_id"])
        finish(b"STDIN 46", c["serial_offset"])
        if dev == "tab5":
            stage = "guest_link"
            c = issue("run", "link")
            finish(b"GUEST_STA True", c["serial_offset"])
            d["guest_link"] = True
        d["markers"] = [x.decode() for x, _ in marks]
        d["offsets"] = [i for _, i in marks]
        d["source_sha256"] = hashof(sources["run"])
        d["write_sha256"] = hashof(sources["write"])
        s = get()
        require(live(s)["state"] == "idle", "not_idle")
        d["virtual_after_ns"] = s["guest_progress"]["virtual_time_ns"]
        stage = "post"
        dump(p / "after.json", s)
        require(
            egress(s) == d["egress"] and s["network"]["mode"] == d["network"],
            "network_changed",
        )
        d["status"] = "PASS"
    except Exception as e:  # noqa: BLE001 - record failure and retain session evidence
        d["failure"] = stage + ":" + safe(e)
    finally:
        if route:
            try:
                for i in range(10):
                    try:
                        z = get(
                            "/evidence?include=manifest,serial,qom,frames,telemetry",
                            binary=True,
                        )
                        break
                    except Fault as e:
                        if i == 9 or not str(e).startswith("http_503_"):
                            raise
                        d["zip_retry"] = d.get("zip_retry", 0) + 1
                        time.sleep(0.8)
                (p / "evidence.zip").write_bytes(z)
                d["zip_sha256"] = hashof(z)
                d["zip_bytes"] = len(z)
                with zipfile.ZipFile(io.BytesIO(z)) as z:
                    require(z.testzip() == None, "crc")
                    m = json.loads(z.read("manifest.json"))
                    require(m["session"]["session_id"] == s["session_id"], "manifest")
                    for name, entry in m["files"].items():
                        b = z.read(name)
                        require(
                            hashof(b) == entry["sha256"] and len(b) == entry["size"],
                            "member",
                        )
                    d["manifest"] = True
                    events = [
                        e for e in m["timeline"] if e["event"] == "workbench_console"
                    ]
                    actual = [
                        (e["action"], e["bytes"], e.get("source_sha256"))
                        for e in events
                    ]
                    dump(p / "commands.json", {"expected": cmd, "actual": actual})
                    require(cmd == actual, "commands")
                    d["commands_verified"] = len(cmd)
                    b = z.read(channels[ch])
                    require(
                        all(
                            b[pos : pos + len(marker)] == marker
                            for marker, pos in marks
                        ),
                        "retained_output",
                    )
                    d["serial_sha256"] = hashof(b)
                    d["wifi"] = wifi(json.loads(z.read("qom/snapshot.json")))
                    d["tcp"] = [
                        sum(
                            e.get("decision") == "allowed"
                            and e.get("dest_port") == port
                            for e in m["timeline"]
                        )
                        for port in (1883, 80)
                    ] + [sum(e.get("decision") == "denied" for e in m["timeline"])]
            except Exception as e:  # noqa: BLE001 - record failure and retain session evidence
                d["evidence_error"] = safe(e)
                d["status"] = "FAIL"
            try:
                stopped = get("?purge=0", method="DELETE")
                dump(p / "stop.json", stopped)
                require(
                    stopped["state"] == "stopped"
                    and not stopped["flash_retained"]
                    and not stopped["worker"]["lease_active"],
                    "stop",
                )
                b = output()
                require(
                    all(b[pos : pos + len(marker)] == marker for marker, pos in marks),
                    "stopped_output",
                )
                d["cleanup"] = True
            except Exception as e:  # noqa: BLE001 - record failure and retain session evidence
                d["stop_error"] = safe(e)
                d["status"] = "FAIL"
        d["end"] = now()
        save()
        print(
            dev,
            mode,
            d["status"],
            d.get("failure", ""),
            d.get("evidence_error", ""),
            d.get("stop_error", ""),
            d.get("tcp"),
            d.get("wifi"),
            flush=True,
        )
    return d


if __name__ == "__main__":
    import argparse

    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("port", type=int)
    ap.add_argument("tag", help="unique batch name")
    ap.add_argument("mode", choices=["stock", "upload", "cloud"])
    ap.add_argument(
        "devices", nargs="*", help="defaults to all supported boards for this mode"
    )
    ap.add_argument("--workers", default=1, type=int)
    ap.add_argument(
        "--wait",
        default=13,
        type=int,
        help="target virtual guest seconds, capped by --host-timeout",
    )
    ap.add_argument(
        "--host-timeout",
        type=int,
        default=120,
        help="Maximum host seconds to wait for guest warmup",
    )
    args = ap.parse_args()
    port, tag, mode, n, wait = args.port, args.tag, args.mode, args.workers, args.wait
    require(Path(tag).name == tag and tag not in ("", ".", ".."), "tag")
    devs = args.devices or (["cores3"] if mode == "cloud" else sorted(prior["devices"]))
    require(
        all(name in prior["devices"] for name in devs) and len(set(devs)) == len(devs),
        "inventory",
    )
    require(
        all(Path(name).name == name and name not in ("", ".", "..") for name in devs),
        "device_name",
    )
    require(mode != "cloud" or devs == ["cores3"], "cloud_inventory")
    require(n > 0 and wait > 0 and 0 < args.host_timeout <= 240, "arguments")
    api = Service(int(port))
    folder = D / tag
    folder.mkdir()
    catalog = api.req("devices")
    refs = {
        it["device_id"]: it.get("workbench_reference_sha256")
        for it in catalog["devices"]
        if it.get("creatable")
    }
    require(
        all(refs.get(name) == prior["devices"][name]["image_sha256"] for name in devs),
        "catalog",
    )
    dump(folder / "catalog-private.json", catalog)
    with ThreadPoolExecutor(max_workers=int(n)) as pool:
        rows = [
            pool.submit(trial, dev, mode, api, folder, int(wait), args.host_timeout)
            for dev in devs
        ]
        misses = [
            r.result()["device"]
            for r in as_completed(rows)
            if r.result()["status"] != "PASS"
        ]
        print("Failures", misses)
        sys.exit(int(bool(misses)))
