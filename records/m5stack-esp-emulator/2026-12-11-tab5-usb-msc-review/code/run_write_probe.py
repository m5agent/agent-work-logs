#!/usr/bin/env python3
"""Review-only runner: how a guest sees a WRITE(10) on the read-only MSC image."""
import argparse
from hashlib import sha256
import json
import re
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

    image = b"".join(sha256(bytes([i])).digest() for i in range(128))
    disk_sha = api("/artifacts", "POST", image)["artifact_id"]
    uploaded = api("/artifacts", "POST", args.firmware.read_bytes())
    imported = api("/firmware", "POST", {
        "device_id": "tab5", "kind": "merged", "artifact_id": uploaded["artifact_id"],
    })
    session = api("/sessions", "POST", {
        "device_id": "tab5", "runtime": "esp32sim", "firmware_id": imported["firmware_id"],
        "usb_msc_image_artifact_id": disk_sha, "ready_marker": "MSC_WPROBE_READY",
        "ready_timeout_seconds": 90, "ttl_seconds": 300,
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
        wait_for(running, "write probe did not reach readiness")
        api(path + "/input", "POST", {"kind": "usb-msc", "action": "attach"})
        wait_for(lambda: "MSC_WPROBE_WRITE" in serial() or "MSC_WPROBE_CSW" in serial(),
                 "guest never resolved the WRITE(10)", 60)
        wait_for(lambda: re.search(r"MSC_WPROBE_(WRITE_PROTECTED|WRITE_STALLED|WRITE_FAILED_OTHER|WRITE_ACCEPTED|WRITE_NO_CSW)", serial()),
                 "no write verdict", 60)
        text = serial()
        for line in text.splitlines():
            if line.startswith("MSC_WPROBE_"):
                print(line)
        result["verdict"] = re.search(
            r"MSC_WPROBE_(WRITE_PROTECTED|WRITE_STALLED|WRITE_FAILED_OTHER|WRITE_ACCEPTED|WRITE_NO_CSW)",
            text)[1]
        result["write_lines"] = [line for line in text.splitlines() if line.startswith("MSC_WPROBE_")]
        # Session health after the rejection: detach must still be accepted and
        # the guest must report the removal.
        receipt = api(path + "/input", "POST", {"kind": "usb-msc", "action": "detach"})
        result["detach_accepted"] = bool(receipt["accepted"])
        result["removed"] = bool(wait_for(lambda: "MSC_REMOVED" in serial(), "no removal", 60))
        # Attach/detach state machine after the rejection.
        result["detach_again_status"] = api(path + "/input", "POST",
                                            {"kind": "usb-msc", "action": "detach"})["http_status"]
        result["reattach_accepted"] = bool(api(path + "/input", "POST",
                                               {"kind": "usb-msc", "action": "attach"}).get("accepted"))
        result["attach_again_status"] = api(path + "/input", "POST",
                                            {"kind": "usb-msc", "action": "attach"})["http_status"]
    finally:
        evidence = api(path + "/evidence?include=manifest,serial,logs", raw=True)
        (args.out / "session.zip").write_bytes(evidence)
        stopped = api(path + "?purge=0", "DELETE")
        result.update({"stopped": stopped["state"], "flash_retained": stopped["flash_retained"],
                       "lease_active": stopped["worker"]["lease_active"]})
    (args.out / "write-result.json").write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
