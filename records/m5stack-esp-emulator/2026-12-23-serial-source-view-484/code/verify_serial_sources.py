import base64
import hashlib
import io
import json
import os
import sys
import threading
import time
import urllib.error
import urllib.request
import uuid
import zipfile
from http.server import ThreadingHTTPServer
from pathlib import Path

from device_service import DeviceService
from serve import Handler


def digest(b):
    return hashlib.sha256(b).hexdigest()


out = Path(sys.argv[1]).resolve()
out.mkdir(exist_ok=True)
token = uuid.uuid4().hex
service = DeviceService(state_dir=out / "state", max_sessions=1)


class Local(Handler):
    api_token = token
    previous_api_token = None

    def log_message(self, *args):
        pass


Local.service = service
server = ThreadingHTTPServer(("localhost", 0), Local)
threading.Thread(target=server.serve_forever, daemon=True).start()


def call(path, payload=None, *, method=None, binary=False, zip_data=False):
    headers = {"Authorization": "Bearer " + token}
    if binary:
        headers.update(
            {
                "X-Artifact-Name": "micropython-s3-v1.26.1.bin",
                "Content-Type": "application/octet-stream",
            }
        )
    elif payload is not None:
        headers["Content-Type"] = "application/json"
        payload = json.dumps(payload).encode()
    request = urllib.request.Request(
        f"http://localhost:{server.server_port}/api/v1" + path,
        payload,
        headers,
        method=method,
    )
    try:
        with urllib.request.urlopen(request, timeout=25) as resp:
            return resp.read() if zip_data else json.load(resp)
    except urllib.error.HTTPError as e:
        raise RuntimeError((path, e.code, e.read().decode())) from e


def serial(path, channel="console"):
    row = call(path + "/serial?raw=1&channel=" + channel)
    data = base64.b64decode(row["data_base64"])
    assert len(data) == row["next_offset"] == row["bytes"]
    return data


path = None
try:
    firmware = Path(sys.argv[2]).read_bytes()
    art = call("/artifacts", firmware, binary=True)
    imported = call(
        "/firmware/import",
        {"device_id": "chain-captain", "artifact_id": art["artifact_id"]},
    )
    assert imported.get("firmware_id"), imported.get("issues")
    session = call(
        "/sessions",
        {
            "device_id": "chain-captain",
            "firmware_id": imported["firmware_id"],
            "runtime": "esp32sim",
            "ttl_seconds": 120,
            "ready_marker": ">>> ",
            "ready_timeout": 15,
            "network": {"mode": "restricted"},
        },
    )
    sid = session["session_id"]
    path = "/sessions/" + sid
    ready = call(path + "/wait", {"ready_marker": ">>> ", "timeout_seconds": 15})
    assert ready["session_id"] == sid
    assert call(path + "/wait", {"timeout_seconds": 10})["state"] == "running"
    guest = service.get_session(sid)

    def until(check):
        deadline = time.monotonic() + 10
        while time.monotonic() < deadline:
            value = check()
            if value:
                return value
            time.sleep(0.015)
        raise AssertionError("Expected serial bytes did not arrive")

    probes_before = call(path + "/qom/list?path=/machine/board")
    assert "chain" in {p["name"] for p in probes_before["properties"]}
    before = until(lambda: (data := serial(path)).endswith(b">>> ") and data)
    channels = call(path)["serial_channels"]
    assert [(c["channel"], c.get("merged", False)) for c in channels] == [
        ("console", True),
        ("uart0", False),
        ("usb-serial-jtag", False),
    ], channels
    assert serial(path, "uart0").endswith(b">>> ")
    pattern = b"ESP-ROM:esp32s3-20210327"
    assert before.count(pattern) == 2, before.count(pattern)
    assert serial(path, "uart0").count(pattern) == 1
    assert serial(path, "usb-serial-jtag").count(pattern) == 1
    echoed = b""
    for ch in b"1+2":
        guest.control.send({"t": "bytes", "src": "uart0", "hex": bytes([ch]).hex()})
        echoed += bytes([ch])
        until(lambda: serial(path, "uart0").endswith(b">>> " + echoed))
        assert serial(path).endswith(b">>> " + echoed)
    guest.control.send({"t": "bytes", "src": "uart0", "hex": "0d"})
    until(lambda: serial(path).endswith(b"3\r\n>>> "))
    responded = call(
        path + "/wait", {"serial_markers": ["3\n>>> "], "timeout_seconds": 5}
    )
    assert responded["state"] == "running"
    crash = call(path + "/crash")
    assert crash["panic"] is None
    assert call(path + "/qom/list?path=/machine/board") == probes_before
    captures = {
        key: serial(path, key) for key in ("console", "uart0", "usb-serial-jtag")
    }
    legacy = call(path + "/serial")
    assert (
        "data_base64" not in legacy and legacy["data"].encode() == captures["console"]
    )
    archive_data = call(path + "/evidence?include=manifest,serial", zip_data=True)
    (out / "evidence.zip").write_bytes(archive_data)
    with zipfile.ZipFile(io.BytesIO(archive_data)) as archive:
        assert archive.testzip() is None
        for channel, name in [
            ("console", "serial.log"),
            ("uart0", "uart0.log"),
            ("usb-serial-jtag", "usb-serial-jtag.log"),
        ]:
            actual = next(
                entry for entry in archive.namelist() if entry.split("/")[-1] == name
            )
            assert archive.read(actual) == captures[channel], (channel, actual)
    summary = {
        "device": "chain-captain",
        "runtime": "esp32sim",
        "runtime_sha256": digest(
            Path(os.environ["M5_ESP32SIM_RUNTIME_DIR"], "esp32sim").read_bytes()
        ),
        "firmware_input_sha256": digest(firmware),
        "firmware_flash_sha256": session["firmware_sha256"],
        "evidence_sha256": digest(archive_data),
        "checks": {
            "prompt_before_input": True,
            "char_echo": echoed.decode(),
            "result": "3",
            "wait": "running",
            "qom_board_properties_unchanged": len(probes_before["properties"]),
            "crash_panic": None,
        },
        "channels": {
            k: {"bytes": len(v), "rom_banners": v.count(pattern), "sha256": digest(v)}
            for k, v in captures.items()
        },
    }
    stopped = call(path + "?purge=0", method="DELETE")
    assert stopped.get("state") == "stopped", stopped.get("state")
    path = None
    summary["checks"]["stopped_and_retained"] = True
    print(json.dumps(summary, indent=2))
finally:
    try:
        if path:
            call(path + "?purge=0", method="DELETE")
    finally:
        service.close_all()
        server.shutdown()
        server.server_close()
