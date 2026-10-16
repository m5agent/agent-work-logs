#!/usr/bin/env python3
"""firmware-review-agent 只读探针。

设计阶段专用：只做「发现 / 下载校验 / 选机匹配」，绝不烧录、复位、上电或提交结论。

用法:
    BURNER_AGENT_TOKEN=... python3 review_probe.py --pending-only
    BURNER_AGENT_TOKEN=... python3 review_probe.py --verify-bin --limit 1
    BURNER_AGENT_TOKEN=... python3 review_probe.py --match-devices

环境变量:
    BURNER_BASE_URL       必填；由 Broker 注入（不写死端点）
    BURNER_AGENT_TOKEN    必填；不打印、不落盘
    CENTER_BASE_URL       必填；由 Broker 注入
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
TOKEN = os.environ.get("BURNER_AGENT_TOKEN", "")

AGENT_PENDING = "/api/v1/integrations/firmwares/agent-review/{kind}/pending"


def _req(url: str, headers: dict | None = None, data: bytes | None = None, timeout: int = 30):
    h = dict(headers or {})
    req = urllib.request.Request(url, data=data, headers=h)
    with urllib.request.urlopen(req, timeout=timeout) as r:
        return r.status, r.read()


def get_json(url: str, headers: dict | None = None, timeout: int = 30) -> dict:
    status, body = _req(url, headers, timeout=timeout)
    return {"status": status, "json": json.loads(body.decode("utf-8"))}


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
    ap.add_argument("--kind", default="firmware-reviews")
    ap.add_argument("--limit", type=int, default=5)
    ap.add_argument("--json", action="store_true")
    args = ap.parse_args()

    if not BURNER or not CENTER:
        print("BURNER_BASE_URL / CENTER_BASE_URL must be injected by the broker", file=sys.stderr)
        return 2
    if not TOKEN and (args.pending_only or args.verify_bin or args.match_devices):
        print("BURNER_AGENT_TOKEN not set", file=sys.stderr)
        return 2

    out: dict = {"ok": True, "probe": "firmware-review-agent/0.1.0 (read-only)"}

    try:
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
