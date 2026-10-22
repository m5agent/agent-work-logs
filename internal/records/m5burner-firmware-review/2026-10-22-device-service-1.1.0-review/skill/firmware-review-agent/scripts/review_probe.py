#!/usr/bin/env python3
"""firmware-review-agent 审查探针。

默认只做「发现 / 下载校验 / 选机匹配」；`--sim-smoke` 会创建一个隔离虚拟 session
（不碰真机）并读取串口/截图/QOM，结束后停止。

用法:
    BURNER_AGENT_TOKEN=... python3 review_probe.py --pending-only
    BURNER_AGENT_TOKEN=... python3 review_probe.py --verify-bin --limit 1
    BURNER_AGENT_TOKEN=... python3 review_probe.py --match-devices

环境变量:
    BURNER_BASE_URL       必填；由 Broker 注入（不写死端点）
    BURNER_AGENT_TOKEN    必填；不打印、不落盘
    CENTER_BASE_URL       必填；由 Broker 注入
    SIM_BASE_URL          模拟器服务基址；--sim-smoke 必填
    SIM_TOKEN             模拟器 Bearer token（可选）
"""
from __future__ import annotations

import argparse
import hashlib
import json
import os
import sys
import tempfile
import urllib.error
import urllib.request

BURNER = os.environ.get("BURNER_BASE_URL", "").rstrip("/")
CENTER = os.environ.get("CENTER_BASE_URL", "").rstrip("/")
SIM = os.environ.get("SIM_BASE_URL", "").rstrip("/")
TOKEN = os.environ.get("BURNER_AGENT_TOKEN", "")
SIM_TOKEN = os.environ.get("SIM_TOKEN", "")
SIM_READY = {
    "frame_nonblank": True,
    "frame_min_bytes": 1024,
    "frame_min_nonblack_pixels": 16,
    "require_all": True,
}

AGENT_PENDING = "/api/v1/integrations/firmwares/agent-review/{kind}/pending"


def _req(url: str, headers: dict | None = None, data: bytes | None = None, timeout: int = 30):
    h = dict(headers or {})
    req = urllib.request.Request(url, data=data, headers=h)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.status, r.read()


def get_json(url: str, headers: dict | None = None, timeout: int = 30) -> dict:
    status, body = _req(url, headers, timeout=timeout)
    return {"status": status, "json": json.loads(body.decode("utf-8"))}


def sim_json(path: str, method: str = "GET", payload: dict | None = None, timeout: int = 60):
    headers = {}
    data = None
    if SIM_TOKEN:
        headers["Authorization"] = f"Bearer {SIM_TOKEN}"
    if payload is not None:
        data = json.dumps(payload).encode()
        headers["Content-Type"] = "application/json"
    req = urllib.request.Request(f"{SIM}/api/v1{path}", data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=timeout) as r:
            return r.status, json.loads(r.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        body = e.read().decode("utf-8", "replace")
        try:
            detail = json.loads(body)
        except Exception:
            detail = body[:500]
        return e.code, {"error": detail}


def sim_frame(session_id: str) -> dict:
    headers = {"Authorization": f"Bearer {SIM_TOKEN}"} if SIM_TOKEN else {}
    req = urllib.request.Request(
        f"{SIM}/api/v1/sessions/{session_id}/frame.png",
        headers=headers,
    )
    with urllib.request.urlopen(req, timeout=30) as r:
        data = r.read()
        return {
            "bytes": len(data),
            "sha256": hashlib.sha256(data).hexdigest(),
            "width": r.headers.get("X-Frame-Width"),
            "height": r.headers.get("X-Frame-Height"),
        }


def sim_bytes(path: str, timeout: int = 60) -> tuple[int, bytes]:
    headers = {"Authorization": f"Bearer {SIM_TOKEN}"} if SIM_TOKEN else {}
    req = urllib.request.Request(f"{SIM}/api/v1{path}", headers=headers)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.status, r.read()


def sim_smoke(device_id: str, qom_path: str = "", qom_property: str = "") -> dict:
    if not SIM:
        raise SystemExit("SIM_BASE_URL is required for --sim-smoke")
    status, created = sim_json(
        "/sessions",
        "POST",
        {
            "device_id": device_id,
            "ttl_seconds": 180,
            "ready": SIM_READY,
            "ready_timeout_seconds": 60,
        },
    )
    if status not in {200, 201, 202}:
        return {"ok": False, "code": "E_SIM_UNAVAILABLE", "http_status": status, "detail": created}
    session_id = created.get("session_id")
    if not session_id:
        return {"ok": False, "code": "E_SIM_UNAVAILABLE", "detail": created}
    result = {
        "ok": True,
        "device_id": device_id,
        "session": {
            "state": created.get("state"),
            "firmware_id": created.get("firmware_id"),
            "firmware_sha256": created.get("firmware_sha256"),
            "firmware_source": created.get("firmware_source"),
        },
    }
    try:
        status, waited = sim_json(
            f"/sessions/{session_id}/wait",
            "POST",
            {"timeout_seconds": 60, "ready": SIM_READY},
            timeout=75,
        )
        result["wait"] = {
            "http_status": status,
            "state": waited.get("state"),
            "ready": waited.get("ready"),
            "ready_reason": waited.get("ready_reason"),
            "first_frame_at": waited.get("first_frame_at"),
        }
        status, serial = sim_json(f"/sessions/{session_id}/serial?offset=0&limit=65536")
        result["serial"] = {
            "http_status": status,
            "bytes": serial.get("bytes"),
            "next_offset": serial.get("next_offset"),
            "tail": (serial.get("data") or "")[-1200:],
        }
        result["frame"] = sim_frame(session_id)
        status, qlist = sim_json(f"/sessions/{session_id}/qom/list?path=/machine")
        result["qom_list"] = {
            "http_status": status,
            "count": len(qlist.get("properties", []) or qlist.get("children", []) or []),
        }
        status, flash = sim_json(f"/sessions/{session_id}/flash?format=sha256")
        result["flash"] = {
            "http_status": status,
            "sha256": flash.get("sha256"),
            "size": flash.get("size"),
        }
        status, events = sim_json(f"/sessions/{session_id}/events")
        result["events"] = {
            "http_status": status,
            "count": len(events.get("events", [])),
            "names": [e.get("event") for e in events.get("events", [])][-8:],
        }
        status, evidence = sim_bytes(
            f"/sessions/{session_id}/evidence?include=manifest,serial,frames,logs,qom"
        )
        result["evidence"] = {
            "http_status": status,
            "bytes": len(evidence),
            "sha256": hashlib.sha256(evidence).hexdigest(),
        }
        if qom_path and qom_property:
            from urllib.parse import quote
            status, qom = sim_json(
                f"/sessions/{session_id}/qom?path={quote(qom_path, safe='')}"
                f"&property={quote(qom_property, safe='')}"
            )
            result["qom"] = {"http_status": status, "path": qom_path, "property": qom_property, "value": qom.get("value")}
    finally:
        status, stopped = sim_json(f"/sessions/{session_id}", "DELETE", timeout=30)
        result["stop"] = {"http_status": status, "state": stopped.get("state")}
    return result


def pending(kind: str, page: int = 1, size: int = 20) -> list[dict]:
    path = AGENT_PENDING.format(kind=kind)
    url = f"{BURNER}{path}?pageNum={page}&pageSize={size}"
    r = get_json(url, {"X-WebBurner-Agent-Token": TOKEN})
    if r["status"] != 200:
        raise SystemExit(f"pending failed: HTTP {r['status']}")
    body = r["json"]
    if body.get("code") != 200:
        raise SystemExit(f"pending failed: code={body.get('code')} msg={body.get('msg')}")
    return body.get("rows") or []


def parse_md(value) -> str:
    """描述字段实测是 {"format":"markdown","content":"..."} 字符串。"""
    if not value:
        return ""
    if isinstance(value, dict):
        return str(value.get("content", ""))
    try:
        obj = json.loads(value)
        if isinstance(obj, dict):
            return str(obj.get("content", ""))
    except Exception:
        pass
    return str(value)


def verify_bin(item: dict) -> dict:
    bf = item.get("binFile") or {}
    url = bf.get("downloadUrl")
    decl_sha, decl_size = bf.get("sha256"), bf.get("fileSize")
    if not url:
        return {"ok": False, "code": "E_DOWNLOAD", "detail": "binFile.downloadUrl missing"}
    h = hashlib.sha256()
    n = 0
    with tempfile.NamedTemporaryFile(delete=True) as tmp:
        with urllib.request.urlopen(url, timeout=180) as r:
            while True:
                chunk = r.read(1 << 20)
                if not chunk:
                    break
                h.update(chunk)
                n += len(chunk)
                tmp.write(chunk)
    actual = h.hexdigest()
    return {
        "ok": (actual == decl_sha and n == decl_size),
        "code": None if (actual == decl_sha and n == decl_size) else "E_HASH_MISMATCH",
        "file_name": bf.get("fileName"),
        "declared_sha256": decl_sha,
        "declared_size": decl_size,
        "actual_sha256": actual,
        "actual_size": n,
        "hash_match": actual == decl_sha,
        "size_match": n == decl_size,
    }


def center_nodes() -> list[dict]:
    r = get_json(f"{CENTER}/api/v1/nodes")
    data = r["json"]
    return data if isinstance(data, list) else data.get("rows") or []


def match_devices(device_names: list[str]) -> dict:
    nodes = center_nodes()
    available, excluded, matched = [], [], []
    for n in nodes:
        t = n.get("target") or {}
        note = (t.get("notes") or "")
        reasons = []
        if not n.get("online"):
            reasons.append("offline")
        if n.get("node_state") != "idle":
            reasons.append(f"state={n.get('node_state')}")
        if n.get("allocatable") is False:
            reasons.append("not_allocatable")
        if n.get("current_task_id"):
            reasons.append("busy_task")
        if any(k in note for k in ("借出", "勿分配", "维护")):
            reasons.append("loaned_or_maintenance")
        ident = " ".join(str(t.get(k) or "") for k in ("display_name", "profile_name", "notes")).lower()
        hit = next((d for d in device_names if d and d.lower() in ident), None)
        entry = {
            "node": n.get("node_id", "")[-6:],
            "display_name": t.get("display_name"),
            "profile_name": t.get("profile_name"),
            "target_state_effective": n.get("target_state_effective"),
        }
        if reasons:
            entry["excluded"] = reasons
            excluded.append(entry)
        else:
            available.append(entry)
            if hit:
                entry["matched_declared"] = hit
                matched.append(entry)
    return {
        "declared": device_names,
        "available": available,
        "excluded": excluded,
        "matched": matched,
        "match_result": "exact" if matched else "none",
    }


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--pending-only", action="store_true")
    ap.add_argument("--verify-bin", action="store_true")
    ap.add_argument("--match-devices", action="store_true")
    ap.add_argument("--sim-smoke", action="store_true")
    ap.add_argument("--device", default="sticks3")
    ap.add_argument("--qom-path", default="")
    ap.add_argument("--qom-property", default="")
    ap.add_argument("--kind", default="firmware-reviews")
    ap.add_argument("--limit", type=int, default=5)
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    if args.sim_smoke:
        if not SIM:
            print("SIM_BASE_URL is required for --sim-smoke", file=sys.stderr)
            return 2
    elif not BURNER or not CENTER:
        print("BURNER_BASE_URL / CENTER_BASE_URL must be injected by the broker", file=sys.stderr)
        return 2
    if not TOKEN and (args.pending_only or args.verify_bin or args.match_devices):
        print("BURNER_AGENT_TOKEN not set", file=sys.stderr)
        return 2

    out: dict = {"ok": True, "probe": "firmware-review-agent/0.3.0"}

    try:
        if args.sim_smoke:
            out["simulator"] = sim_smoke(args.device, args.qom_path, args.qom_property)
            out["ok"] = bool(out["simulator"].get("ok"))
        if args.pending_only or args.verify_bin:
            rows = pending(args.kind, size=args.limit)[: args.limit]
            out["pending_total"] = len(rows)
            out["items"] = [
                {
                    "firmwareId": r.get("firmwareId"),
                    "versionId": r.get("versionId"),
                    "firmwareName": r.get("firmwareName"),
                    "versionName": r.get("versionName"),
                    "deviceNames": r.get("deviceNames"),
                    "deviceCodes": r.get("deviceCodes"),
                    "status": r.get("status"),
                    "allowedActions": r.get("allowedActions"),
                    "binFile": (r.get("binFile") or {}),
                    "firmwareDescription": parse_md(r.get("firmwareDescription"))[:120],
                    "versionDescription": parse_md(r.get("versionDescription"))[:120],
                }
                for r in rows
            ]
            if args.verify_bin:
                out["verify"] = [verify_bin(r) for r in rows]
        if args.match_devices:
            rows = pending(args.kind, size=args.limit)[: args.limit]
            out["device_match"] = [
                {"versionId": r.get("versionId"), **match_devices(r.get("deviceNames") or [])}
                for r in rows
            ]
    except urllib.error.HTTPError as e:
        out = {"ok": False, "code": "E_DISCOVERY", "http_status": e.code, "detail": e.read()[:200].decode("utf-8", "replace")}
    except Exception as e:  # noqa: BLE001
        out = {"ok": False, "code": "E_INTERNAL", "detail": f"{type(e).__name__}: {e}"}

    print(json.dumps(out, ensure_ascii=False, indent=2))
    return 0 if out.get("ok") else 1


if __name__ == "__main__":
    raise SystemExit(main())
