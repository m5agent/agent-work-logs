#!/usr/bin/env python3
"""Review-only runner: usb-hid still attaches and enumerates through DWC2.

Uses the MSC sector probe as a generic USB host enumerator: the gamepad's
configuration descriptor is not the MSC layout, so the guest prints
MSC_BAD_CONFIGURATION after it opened and read the active configuration. That
proves the HID attach path still reaches the guest host stack in the same
session type.
"""
import argparse
from hashlib import sha256
import json
import sys
from pathlib import Path
from urllib.error import HTTPError
from urllib.request import Request, urlopen

sys.path.insert(0, "tests/firmware/tab5_usb_msc")
from run_service import wait_for  # noqa: E402


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--url", required=True)
    parser.add_argument("--token-file", type=Path, required=True)
    parser.add_argument("--firmware", type=Path, required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args()
    token = args.token_file.read_text().strip()
    args.out.mkdir(parents=True, exist_ok=True)

    def api(path, method="GET", body=None, *, raw=False):
        headers = {"Authorization": "Bearer " + token}
        if isinstance(body, bytes):
            headers["Content-Type"] = "application/octet-stream"
        elif body is not None:
            headers["Content-Type"] = "application/json"
            body = json.dumps(body).encode()
        request = Request(args.url.rstrip("/") + "/api/v1" + path, method=method,
                          headers=headers, data=body)
        try:
            with urlopen(request, timeout=60) as response:
                data = response.read()
        except HTTPError as error:
            return {"http_status": error.code, "body": json.loads(error.read())}
        return data if raw else {**json.loads(data), "http_status": 200}

    uploaded = api("/artifacts", "POST", args.firmware.read_bytes())
    imported = api("/firmware", "POST", {
        "device_id": "tab5", "kind": "merged", "artifact_id": uploaded["artifact_id"],
    })
    session = api("/sessions", "POST", {
        "device_id": "tab5", "runtime": "esp32sim", "firmware_id": imported["firmware_id"],
        "ready_marker": "MSC_PROBE_READY", "ready_timeout_seconds": 90, "ttl_seconds": 300,
    })
    path = "/sessions/" + session["session_id"]

    def running():
        state = api(path)
        if state["state"] in {"failed", "stopped"}:
            raise RuntimeError(state.get("error") or state["state"])
        return state if state["state"] == "running" else None

    def serial():
        return api(path + "/serial")["data"]

    result = {}
    try:
        state = wait_for(running, "HID check session did not start")
        result["msc_image_bound"] = "usb_msc_image_artifact_id" in state
        result["unbound_msc_attach"] = api(path + "/input", "POST",
                                           {"kind": "usb-msc", "action": "attach"})["http_status"]
        attach = api(path + "/input", "POST", {"kind": "usb-hid", "action": "attach", "device": "gamepad"})
        result["hid_attach_accepted"] = bool(attach.get("accepted"))
        wait_for(lambda: "MSC_BAD_CONFIGURATION" in serial() or "MSC_ENUMERATED" in serial(),
                 "guest never opened the HID device", 60)
        result["guest_saw_device"] = "MSC_BAD_CONFIGURATION" in serial()
        result["hid_report_accepted"] = bool(
            api(path + "/input", "POST", {"kind": "usb-hid", "action": "report", "report": [0, 0, 1]})
            .get("accepted"))
        detach = api(path + "/input", "POST", {"kind": "usb-hid", "action": "detach"})
        result["hid_detach_accepted"] = bool(detach.get("accepted"))
        result["removed"] = bool(wait_for(lambda: "MSC_REMOVED" in serial(), "no HID removal", 60))
        result["serial_markers"] = [line for line in serial().splitlines()
                                    if line.startswith("MSC_") or line.startswith("USB transfer")][:12]
    finally:
        evidence = api(path + "/evidence?include=manifest,serial,logs", raw=True)
        (args.out / "session.zip").write_bytes(evidence)
        stopped = api(path + "?purge=0", "DELETE")
        result.update({"stopped": stopped["state"], "flash_retained": stopped["flash_retained"],
                       "lease_active": stopped["worker"]["lease_active"]})
        result["evidence_zip_sha256"] = sha256(evidence).hexdigest()
    (args.out / "hid-result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
