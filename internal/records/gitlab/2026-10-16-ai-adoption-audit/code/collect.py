#!/usr/bin/env python3
from __future__ import annotations

import concurrent.futures as cf
import hashlib
import json
import os
import re
import subprocess
import sys
import time
from datetime import datetime, timezone
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RAW = ROOT / "work" / "audit" / "raw"
API_CACHE = RAW / "_api"
RAW.mkdir(parents=True, exist_ok=True)
API_CACHE.mkdir(parents=True, exist_ok=True)

HOST = os.environ.get("GLAB_HOST")
if not HOST:
    raise SystemExit("set GLAB_HOST to the internal GitLab host before running")
WINDOW_START_30 = "2026-09-16T00:00:00+08:00"
WINDOW_START_90 = "2026-07-16T00:00:00+08:00"
WINDOW_END = datetime.now(timezone.utc).isoformat()
MAX_WORKERS = 6

TARGET_DIRS = [
    ".github",
    ".github/agents",
    ".github/prompts",
    ".github/workflows",
    ".claude",
    ".codex",
    ".cursor",
    ".gemini",
    "docs",
    "tests",
    "test",
]

AGENT_FILE_RE = re.compile(
    r"(^|/)(AGENTS\.md|CLAUDE\.md|GEMINI\.md|\.cursorrules|\.windsurfrules|"
    r"\.aider\.conf\.yml|\.mcp\.json|copilot-instructions\.md)$",
    re.I,
)
AI_RE = re.compile(r"codex|claude|cursor|copilot|m5agent|dev\.bot|generated with|co-authored-by", re.I)
AI_BRANCH_RE = re.compile(r"(^|[/_-])(codex|claude|cursor|copilot|m5agent|agent)([/_-]|$)", re.I)
BOT_RE = re.compile(r"m5agent|dev\.bot|bot", re.I)
CONVENTIONAL_RE = re.compile(r"^(feat|fix|docs|style|refactor|perf|test|build|ci|chore|revert)(\([^)]*\))?:", re.I)


def cache_path(endpoint: str, page: int | None = None) -> Path:
    key = endpoint + (f"|page={page}" if page is not None else "")
    return API_CACHE / f"{hashlib.sha1(key.encode()).hexdigest()}.json"


def call_api(endpoint: str, page: int | None = None, retries: int = 3):
    cp = cache_path(endpoint, page)
    if cp.exists():
        try:
            return json.loads(cp.read_text())
        except Exception:
            pass
    url = endpoint
    if page is not None:
        sep = "&" if "?" in url else "?"
        url = f"{url}{sep}page={page}&per_page=100"
    last_err = None
    for attempt in range(retries):
        try:
            p = subprocess.run(
                ["glab", "api", "--hostname", HOST, url],
                text=True,
                capture_output=True,
                timeout=90,
            )
            if p.returncode != 0:
                raise RuntimeError((p.stderr or p.stdout).strip()[:800])
            data = json.loads(p.stdout)
            cp.write_text(json.dumps(data, ensure_ascii=False))
            return data
        except Exception as e:
            last_err = e
            if attempt < retries - 1:
                time.sleep(1.2 * (attempt + 1))
    raise RuntimeError(f"api failed: {endpoint}: {last_err}")


def call_paginated(endpoint: str, max_pages: int = 20):
    rows = []
    for page in range(1, max_pages + 1):
        data = call_api(endpoint, page)
        if not isinstance(data, list):
            raise RuntimeError(f"expected list for {endpoint}: {type(data).__name__}")
        rows.extend(data)
        if len(data) < 100:
            break
    return rows


def fetch_projects():
    rows = []
    for page in range(1, 12):
        data = call_api("projects?simple=true&order_by=last_activity_at&sort=desc", page)
        if not isinstance(data, list):
            raise RuntimeError("projects response is not a list")
        rows.extend(data)
        if len(data) < 100:
            break
    # Deduplicate defensively by id.
    by_id = {int(p["id"]): p for p in rows}
    projects = [by_id[k] for k in sorted(by_id)]
    (ROOT / "work" / "audit" / "projects.json").write_text(json.dumps(projects, ensure_ascii=False, indent=2))
    return projects


def fetch_tree(project_id: int, path: str | None = None, recursive: bool = True):
    ep = f"projects/{project_id}/repository/tree?recursive={'true' if recursive else 'false'}"
    if path:
        # URL-encode slash is accepted by GitLab when passed as a query value.
        ep += "&path=" + path.replace("/", "%2F")
    try:
        return call_paginated(ep, max_pages=8)
    except Exception as e:
        return {"_error": str(e)}


def collect_one_base(project: dict):
    pid = int(project["id"])
    rec = {
        "project": project,
        "generated_at": datetime.now(timezone.utc).isoformat(),
        "errors": [],
    }
    try:
        rec["commits_30d"] = call_paginated(
            f"projects/{pid}/repository/commits?since={WINDOW_START_30}&until={WINDOW_END}&with_stats=true",
            max_pages=20,
        )
    except Exception as e:
        rec["errors"].append(f"commits_30d: {e}")
        rec["commits_30d"] = []
    try:
        rec["commits_90d"] = call_paginated(
            f"projects/{pid}/repository/commits?since={WINDOW_START_90}&until={WINDOW_END}",
            max_pages=20,
        )
    except Exception as e:
        rec["errors"].append(f"commits_90d: {e}")
        rec["commits_90d"] = []
    try:
        rec["branches"] = call_paginated(f"projects/{pid}/repository/branches", max_pages=5)
    except Exception as e:
        rec["errors"].append(f"branches: {e}")
        rec["branches"] = []
    rec["root_tree"] = fetch_tree(pid, None, True)
    rec["trees"] = {}
    for d in TARGET_DIRS:
        tree = fetch_tree(pid, d, True)
        if isinstance(tree, list) and tree:
            rec["trees"][d] = tree
        elif isinstance(tree, dict) and tree.get("_error"):
            rec["errors"].append(f"tree {d}: {tree['_error']}")
    try:
        rec["merge_requests_90d"] = call_paginated(
            f"projects/{pid}/merge_requests?scope=all&state=all&updated_after={WINDOW_START_90}",
            max_pages=5,
        )
    except Exception as e:
        rec["errors"].append(f"merge_requests_90d: {e}")
        rec["merge_requests_90d"] = []
    return rec


def main():
    projects = fetch_projects()
    candidates = [p for p in projects if p.get("last_activity_at", "") >= WINDOW_START_30]
    print(f"projects={len(projects)} last_activity_candidates_30d={len(candidates)}", flush=True)
    recs = []
    with cf.ThreadPoolExecutor(max_workers=MAX_WORKERS) as ex:
        futs = {ex.submit(collect_one_base, p): p for p in candidates}
        done = 0
        for fut in cf.as_completed(futs):
            p = futs[fut]
            done += 1
            try:
                rec = fut.result()
            except Exception as e:
                rec = {"project": p, "errors": [f"collect_one_base: {e}"], "commits_30d": [], "commits_90d": [], "branches": [], "root_tree": [], "trees": {}, "merge_requests_90d": []}
            recs.append(rec)
            if rec.get("commits_30d"):
                print(f"[{done}/{len(candidates)}] active {p.get('path_with_namespace')} commits30={len(rec['commits_30d'])}", flush=True)
        # save per project
        for rec in recs:
            pid = int(rec["project"]["id"])
            (RAW / f"{pid}.json").write_text(json.dumps(rec, ensure_ascii=False, indent=2))
    active = [r for r in recs if r.get("commits_30d")]
    print(f"commit_active_30d={len(active)}", flush=True)
    summary = [
        {
            "id": int(r["project"]["id"]),
            "path": r["project"].get("path_with_namespace"),
            "namespace_kind": (r["project"].get("namespace") or {}).get("kind"),
            "commits_30d": len(r.get("commits_30d", [])),
            "commits_90d": len(r.get("commits_90d", [])),
            "errors": r.get("errors", []),
        }
        for r in recs
    ]
    (ROOT / "work" / "audit" / "collection-summary.json").write_text(json.dumps(summary, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
