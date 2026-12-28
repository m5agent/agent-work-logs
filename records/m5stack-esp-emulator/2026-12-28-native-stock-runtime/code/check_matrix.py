"""Check published matrix rows and digests offline. Raw guest ZIPs stay private."""

import hashlib
import json
import re
import sys
from pathlib import Path


def digest(data):
    return hashlib.sha256(
        data if isinstance(data, bytes) else data.encode()
    ).hexdigest()


def verify(folder):
    digits = re.compile("[0-9a-f]{64}")
    report = json.loads((folder / "uiflow.summary.json").read_text())
    attempts = (folder / "uiflow.attempts.json").read_bytes()
    assert digest(attempts) == report["attempts_sha256"]
    prior = json.loads(attempts)["earlier_attempts"]
    assert len(report["devices"]) == report["catalog_models"] == 40
    assert len(report["unsupported"]) == 5
    counts = {
        mode: {key: 0 for key in report["modes"][mode]}
        for mode in ["stock", "upload", "cloud"]
    }
    sources = report["sources"]
    for key, expected in report["source_sha256"].items():
        assert digest(sources[key]) == expected
    seen = set()
    for name, board in report["devices"].items():
        assert name not in report["unsupported"]
        runtime = report["runtimes"][board["runtime"]]
        assert re.fullmatch(r"[0-9a-f]{40}", runtime["commit"])
        for obj, fields in [
            (runtime, ["binary_sha256", "rom_sha256", "service_patch_sha256"]),
            (board, ["image_sha256", "padded_sha256"]),
        ]:
            assert all(digits.fullmatch(obj[k]) for k in fields)
        modes = set()
        for trial in board["trials"]:
            assert trial["status"] == "PASS"
            assert trial["zip_sha256"] not in seen and digits.fullmatch(
                trial["zip_sha256"]
            )
            seen.add(trial["zip_sha256"])
            assert digits.fullmatch(trial["serial_sha256"])
            mpy, serial = trial["markers"]
            nonce = re.fullmatch("MPY_([0-9a-f]{8}) 42", mpy)[1]
            assert serial == f"SERIAL_{nonce} 43"
            for k, field in [("run", "source_sha256"), ("write", "write_sha256")]:
                assert trial[field] == digest(sources[k].replace("_N", "_" + nonce))
            assert trial["commands_verified"] == 7 + int(
                board["channel"] == "usb-cdc"
            ) + int(name == "tab5")
            offsets = trial["offsets"]
            assert (
                sorted(set(offsets)) == offsets
                and offsets[0] >= 0
                and len(offsets) == 5 + int(name == "tab5")
            )
            if "policy_observation" in trial:
                continue
            mode = trial["mode"]
            if mode in modes:
                continue
            modes.add(mode)
            row = counts[mode]
            row["boards"] += 1
            if name == "tab5":
                assert trial["guest_link"] and "dhcp" not in trial
                row["guest_sta"] += 1
            else:
                assert (
                    all(trial["dhcp"]) and trial["wifi"][0] and all(trial["wifi"][3:])
                )
                row["dhcp_before_after"] += 1
            if name in ("atom-echo", "atomu"):
                assert board["egress"] == "no_cloud_endpoints" and not any(
                    trial["tcp"][:2]
                )
            else:
                assert board["egress"] == "granted" and trial["tcp"][0] >= 1
                row["allowed_1883"] += 1
            if name == "cores3":
                assert trial["pairing_field_and_six_digits"] and digits.fullmatch(
                    trial["frame_sha256"]
                )
                row["pairing_window"] += 1
        assert modes == (
            {"stock", "upload", "cloud"} if name == "cores3" else {"stock", "upload"}
        )
    assert counts == report["modes"]
    sessions = report["sessions"]
    assert len(seen) == sessions["console_pass"]
    assert len(seen) + len(prior) == sessions["attempts"]
    assert (
        sessions["pre_stop_manifest"] + sessions.get("post_stop_manifest", 0)
        == sessions["created"]
        == sessions["stopped_purge_0_no_lease_no_flash"]
    )
    assert sessions["pre_stop_manifest"] >= len(seen)
    initial = (folder / "uiflow.initial.summary.json").read_bytes()
    assert digest(initial) == report["initial_sha256"]
    prior = json.loads(initial)
    assert prior["modes"] == counts
    assert prior["source_commit"] != report["source_commit"]
    assert all(prior["runtime_commit"] == r["commit"] for r in report["runtimes"])
    prior_receipts = set()
    for mode in counts:
        expected = set(report["devices"]) if mode != "cloud" else {"cores3"}
        assert set(prior["passed"][mode]) == expected
        for receipt in prior["passed"][mode].values():
            assert (
                digits.fullmatch(receipt)
                and receipt not in seen
                and receipt not in prior_receipts
            )
            prior_receipts.add(receipt)
    stats = prior["sessions"]
    assert len(prior_receipts) == stats["console_pass"]
    assert len(prior_receipts) + len(prior["earlier_attempts"]) == stats["attempts"]
    assert (
        stats["pre_stop_manifest"] + stats["post_stop_manifest"]
        == stats["created"]
        == stats["stopped_purge_0_no_lease_no_flash"]
    )
    shared = report["concurrent_shared_images"]
    assert all(shared[mode]["workers"] == 6 for mode in ["stock", "upload"])
    groups = [report["devices"][name]["image_sha256"] for name in shared["devices"]]
    assert len(set(groups)) == 3 and all(groups.count(sha) == 2 for sha in groups)
    print(counts)


if __name__ == "__main__":
    verify(Path(sys.argv[1]))
