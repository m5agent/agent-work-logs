#!/usr/bin/env python3
"""Replay session ownership against an isolated, file-configured Device Service."""

import argparse
import hashlib
from http.client import HTTPConnection
import io
import json
import os
from pathlib import Path
import secrets
import signal
import socket
import subprocess
import sys
import tempfile
import time
from urllib.error import HTTPError, URLError
from urllib.parse import urlencode
from urllib.request import Request, urlopen
import zipfile


def wait_for(check, timeout=25):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            result = check()
        except (URLError, ConnectionError):
            result = None
        if result:
            return result
        time.sleep(0.15)
    raise AssertionError("timed out waiting for the expected service state")


def run(args):
    root = Path.cwd()
    run_dir = Path(tempfile.mkdtemp(prefix="replay-", dir=args.output)).resolve()
    state = run_dir / "state"
    owner, replacement, administrator = (secrets.token_hex(32) for _ in range(3))
    control_path, previous_path, admin_path = (run_dir / name for name in ("current", "previous", "administrator"))

    def store(path, credential):
        temporary = path.with_suffix(".next")
        temporary.write_text(credential + "\n")
        temporary.chmod(0o600)
        temporary.replace(path)

    store(control_path, owner)
    store(admin_path, administrator)
    with socket.socket() as sock:
        sock.bind(("127.0.0.1", 0))
        port = sock.getsockname()[1]
    address = f"http://127.0.0.1:{port}"

    def request(path, token=None, method="GET", data=None, expected=200, *, raw=False, api=True):
        headers = {"Authorization": f"Bearer {token}"} if token else {}
        if isinstance(data, bytes):
            headers["Content-Type"] = "application/octet-stream"
        elif data is not None:
            headers["Content-Type"] = "application/json"
            data = json.dumps(data).encode()
        req = Request(address + ("/api/v1" if api else "") + path, data=data, headers=headers, method=method)
        try:
            response = urlopen(req, timeout=8)
        except HTTPError as error:
            response = error
        with response:
            payload = response.read()
            if expected is None:
                return response.code
            assert response.code == expected, (method, path, response.code, payload[:400])
            return payload if raw else json.loads(payload)

    env = os.environ | {"M5_ESP32SIM_RUNTIME_DIR": str(args.runtime.resolve())}
    command = [sys.executable, "platform/tools/serve.py", str(port), "--state-dir", str(state),
               "--worker-state", str(state / "worker.json"), "--api-token-file", str(control_path),
               "--api-token-previous-file", str(previous_path), "--session-admin-token-file", str(admin_path)]
    target = None
    with (run_dir / "service.log").open("wb") as logs:
        service = subprocess.Popen(command, env=env, stdout=logs, stderr=subprocess.STDOUT)
        try:
            wait_for(lambda: request("/health"))
            artifact = request("/artifacts", owner, "POST", args.firmware.read_bytes(), 201)
            firmware = request("/firmware", owner, "POST", {
                "device_id": "nanoc6", "kind": "merged", "artifact_id": artifact["artifact_id"],
            }, 201)
            instance = {"instance_id": request("/devices", owner)["workbench_instance_id"]}
            ticket = request("/sessions/prepare-create", owner, "POST", instance, 201)
            lookup = {**instance, "idempotency_key": ticket["idempotency_key"]}
            create_payload = {
                "device_id": "nanoc6", "firmware_id": firmware["firmware_id"], "ttl_seconds": 180,
                "network": {"profile": "esp32sim-sta", "mode": "restricted", "ssid": "esp32sim", "psk": "esp32sim-pass"},
                "ble": {"active_scan": True}, "idempotency_key": ticket["idempotency_key"],
            }
            created = request("/sessions", owner, "POST", create_payload, 202)
            sid = created["session_id"]
            target = "/sessions/" + sid

            def running():
                status = request(target, owner)
                assert status["state"] not in ("failed", "stopped"), status.get("error")
                return status if status["state"] == "running" else None

            status = wait_for(running)
            for credential in (owner, administrator):
                assert [row["session_id"] for row in request("/sessions", credential)["sessions"]] == [sid]
            marker = "2nd stage bootloader"
            channel = "/serial?channel=usb-serial-jtag&limit=65536"

            def serial_ready():
                data = request(target + channel, owner)["data"]
                return data if marker in data and "packets transmitted, 4 received" in data else None

            serial = wait_for(serial_ready, 45)
            (run_dir / "uart.txt").write_text(serial)
            qom = "/qom?" + urlencode({"path": "/machine/soc/ble", "property": "events"})
            request(target + qom, owner)
            request(target + "/input", owner, "POST", {"kind": "ble", "action": "connect"})
            connection = "connection established; status=0"
            wait_for(lambda: connection in request(target + channel, owner)["data"])
            assert request("/sessions/reconcile-create", owner, "POST", lookup)["session_id"] == sid
            assert request("/worker", administrator)["active_lease_ids"] == [sid]

            store(previous_path, owner)
            store(control_path, replacement)
            service.send_signal(signal.SIGHUP)
            wait_for(lambda: request("/sessions", replacement, expected=None) == 200)
            assert request(target, owner)["state"] == "running"
            assert request("/sessions", replacement)["sessions"] == []
            for method, suffix in (
                ("GET", ""), ("GET", channel), ("GET", qom), ("GET", "/frame.png"),
                ("GET", "/evidence"), ("POST", "/stop"), ("DELETE", "?purge=1"),
            ):
                body = request(target + suffix, replacement, method, expected=404)
                assert body["error"]["code"] == "unknown_session"
            assert request("/worker", administrator)["active_lease_ids"] == [sid]
            assert sid not in json.dumps(request("/worker", replacement))
            state_path = state / "sessions" / sid / "session.json"
            if state_path.is_relative_to(root):
                request("/" + state_path.relative_to(root).as_posix(), expected=404, raw=True, api=False)
                request("/" + admin_path.relative_to(root).as_posix(), expected=404, raw=True, api=False)
            previous_path.unlink()
            service.send_signal(signal.SIGHUP)
            wait_for(lambda: request(target, owner, expected=None) == 401)
            request("/sessions", owner, expected=401)
            request(target, owner, "DELETE", expected=401)
            assert request("/sessions", replacement)["sessions"] == []
            request(target, replacement, expected=404)
            request(target, replacement, "DELETE", expected=404)
            pending = request("/sessions/reconcile-create", replacement, "POST", lookup)
            assert (pending["state"], pending["session_id"]) == ("pending", None)

            assert request(target, administrator)["state"] == "running"
            assert marker in request(target + channel, administrator)["data"]
            request("/observatory/snapshot", replacement, expected=403)

            draining = request("/worker/drain", administrator, "POST")["worker"]
            assert draining["active_lease_ids"] == [sid]
            retry = {key: value for key, value in create_payload.items() if key != "idempotency_key"}
            denied = request("/sessions", replacement, "POST", retry, expected=503)["error"]
            assert denied["code"] == "worker_not_accepting"
            worker_view = denied["worker"]
            assert worker_view["active_lease_count"] == 1
            for field, empty in (("active_leases", {}), ("active_lease_ids", []),
                                 ("abandoned_leases", []), ("recent_results", [])):
                assert worker_view[field] == empty
            assert sid not in json.dumps(denied)
            request("/worker/resume", administrator, "POST")

            http_connection = HTTPConnection("127.0.0.1", port, timeout=8)
            try:
                http_connection.putrequest("GET", "/api/v1/observatory/snapshot")
                http_connection.putheader("Authorization", f"Bearer {administrator}")
                http_connection.putheader("authorization", f"Bearer {replacement}")
                http_connection.endheaders()
                with http_connection.getresponse() as response:
                    assert response.status == 400
                    assert json.load(response)["error"]["code"] == "ambiguous_authorization"
            finally:
                http_connection.close()

            ledger = state / "preview-state.sqlite"
            backup = ledger.with_suffix(".previous")
            if ledger.exists():
                ledger.rename(backup)
            try:
                ledger.write_text("Unreadable test ledger")
                for path, method, body in (
                    (target + "/stop", "POST", {"purge": True}),
                    (target + "?purge=1", "DELETE", None),
                ):
                    blocked = request(path, administrator, method, body, expected=409)["error"]
                    assert blocked["code"] == "retained_preview_history" and blocked["retention_reason"] == "retention_barrier"
                assert request(target, administrator)["state"] == "running"
            finally:
                ledger.unlink()
                if backup.exists():
                    backup.rename(ledger)

            browser_summary = json.loads(subprocess.check_output(
                ["node", str(args.browser_check), address, str(control_path), str(admin_path), sid, marker],
                text=True, timeout=65,
            ))

            request(target + qom, administrator)
            evidence = request(target + "/evidence?include=network", administrator, raw=True)
            with zipfile.ZipFile(io.BytesIO(evidence)) as bundle:
                assert bundle.testzip() is None
                manifest = json.loads(bundle.read("manifest.json"))
                assert manifest["files"]
            (run_dir / "evidence.zip").write_bytes(evidence)
            stopped = request(target + "/stop", administrator, "POST", {"purge": False})
            assert stopped["state"] == "stopped" and not stopped["worker"]["lease_active"]
            assert request("/worker", administrator)["active_lease_count"] == 0
            assert request(target, administrator)["state"] == "stopped"
            released = request("/sessions/reconcile-create", replacement, "POST", lookup)
            assert (released["state"], released["session_id"]) == ("released", None)
            runtime = status["flash"]["runtime_identity"]
            summary = {
                "result": "PASS",
                "device": "NanoC6",
                "firmware_sha256": artifact["sha256"],
                "runtime": {key: runtime[key] for key in ("commit", "binary_sha256", "rom_sha256", "board")},
                "profile": "esp32sim-sta restricted",
                "uart_boot_marker": marker,
                "uart_ping_summary": next(line for line in serial.splitlines() if "packets transmitted, 4 received" in line),
                "controller_input": "Virtual BLE central connect",
                "controller_serial_marker": connection,
                "qom_read": {"path": "/machine/soc/ble", "property": "events", "http": 200},
                "owner_control": "create, list, detail, serial, QOM and workbench binding verified",
                "replacement_control": "empty list and matching 404 on all direct routes tested",
                "retired_control": "401 on list, detail and stop",
                "admin": "read, capture valid evidence ZIP and stop with purge=0",
                "lease": "1 before denied changes, 0 after administrator stop",
                "drain_create_error": "503; 1 foreign lease counted, private fields empty",
                "duplicate_authorization": "400 ambiguous_authorization",
                "purge_barrier": "POST and DELETE returned 409; guest remained running",
                "observatory_browser": browser_summary,
                "workbench_recovery": ["pending, null", "released, null"],
                "evidence_zip_sha256": hashlib.sha256(evidence).hexdigest(),
                "evidence_zip_bytes": len(evidence),
            }
            print(json.dumps(summary, indent=2))
        finally:
            try:
                if target:
                    request(target + "?purge=0", administrator, "DELETE", expected=None)
            finally:
                service.send_signal(signal.SIGINT)
                try:
                    service.wait(timeout=15)
                except subprocess.TimeoutExpired:
                    service.kill()
                    service.wait(timeout=5)
                control_path.unlink(missing_ok=True)
                previous_path.unlink(missing_ok=True)
                admin_path.unlink(missing_ok=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--runtime", type=Path, required=True)
    parser.add_argument("--firmware", type=Path, required=True)
    parser.add_argument("--browser-check", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()
    args.output.mkdir(parents=True, exist_ok=True)
    run(args)
