#!/usr/bin/env python3
from __future__ import annotations

import csv
import hashlib
import json
import math
import re
import statistics
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
RAW = ROOT / "work" / "audit" / "raw"
OUT = ROOT / "work" / "audit"
SAMPLES = ROOT / "work" / "audit" / "samples"

AI_RE = re.compile(r"codex|claude|cursor|copilot|m5agent|dev\.bot|generated with|co-authored-by", re.I)
AI_BRANCH_RE = re.compile(r"(^|[/_-])(codex|claude|cursor|copilot|m5agent|agent)([/_-]|$)", re.I)
BOT_RE = re.compile(r"m5agent|dev\.bot|(^|[\s._-])bot([\s._-]|$)", re.I)
SELF_RE = re.compile(r"(^|[\s._-])(m5agent|dev\.bot)([\s._-]|$)", re.I)
CONVENTIONAL_RE = re.compile(r"^(feat|fix|docs|style|refactor|perf|test|build|ci|chore|revert)(\([^)]*\))?:", re.I)
AGENT_INSTR_RE = re.compile(r"(^|/)(AGENTS\.md|CLAUDE\.md|GEMINI\.md|\.cursorrules|\.windsurfrules|\.aider\.conf\.yml|copilot-instructions\.md)$", re.I)
TOOL_CONFIG_RE = re.compile(r"(^|/)(\.mcp\.json|\.claude/|\.codex/|\.codex_backups/|\.cursor/|\.gemini/)|(^|/)\.agents/skills/", re.I)
AGENT_ROLE_RE = re.compile(r"\.github/(agents|prompts)/|(^|/)(agents|prompts)/", re.I)
AI_WORKFLOW_RE = re.compile(r"(^|/)(\.github/workflows|\.gitlab-ci\.yml|[^/]+\.ya?ml)$", re.I)
AI_WORKFLOW_NAME_RE = re.compile(r"codex|claude|cursor|copilot|agent|ai[-_/]|review", re.I)
AI_ARTIFACT_RE = re.compile(r"(^|/)(SKILL\.md|ai-diagrams/|knowledge-base/.*(AGENTS\.md|skill)|uiflow2-coder|m5stack-assistant)|(^|/)\.agents/skills/", re.I)
TEST_PATH_RE = re.compile(r"(^|/)(tests?|specs?)(/|$)|(_test|\.test\.|_spec\.|test_)", re.I)
DOC_PATH_RE = re.compile(r"(^|/)(docs?|readme|contributing|changelog)([./_-]|$)", re.I)
FMT_FILE_RE = re.compile(r"(^|/)(\.clang-format|\.editorconfig|\.pre-commit-config\.yaml|\.eslintrc.*|eslint\.config.*|\.prettierrc.*|prettier\.config.*|ruff\.toml|\.flake8|setup\.cfg|pyproject\.toml|rustfmt\.toml)$", re.I)
TYPE_FILE_RE = re.compile(r"(^|/)(mypy\.ini|pyrightconfig\.json|tsconfig\.json|deno\.json|package\.json)$", re.I)
LOCK_FILE_RE = re.compile(r"(^|/)(package-lock\.json|pnpm-lock\.yaml|yarn\.lock|poetry\.lock|Pipfile\.lock|requirements[^/]*\.txt|Cargo\.lock|go\.sum|Gemfile\.lock|uv\.lock)$", re.I)
CI_RE = re.compile(r"(^|/)(\.gitlab-ci\.yml|\.github/workflows/[^/]+)$", re.I)
CODE_RE = re.compile(r"\.(c|cc|cpp|cxx|h|hpp|ino|py|js|jsx|ts|tsx|go|rs|java|kt|kts|swift|m|mm|rb|php|sh|bash|cmake)$", re.I)
BINARY_RE = re.compile(r"\.(png|jpe?g|gif|webp|pdf|zip|gz|7z|bin|elf|hex|uf2|so|dylib|dll|exe|woff2?|ttf|otf|mp4|mov)$", re.I)
STRUCT_HEADER_RE = re.compile(r"(?im)^(#{1,4}\s+|\*\*?(summary|changes?|validation|verification|testing|tested|impact|risk|rollback|notes?|why|root cause|what changed|how tested)\b|[A-Za-z][A-Za-z ]{2,30}:\s*$)")
STRUCT_BULLET_RE = re.compile(r"(?m)^\s*(?:[-*+]|\d+[.)])\s+\S")
STRUCT_VERIFY_RE = re.compile(r"(?i)\b(test(?:ed|ing)?|verif(?:y|ied|ication)|validated|validation|build(?:ing| passed)?|flash(?:ed)?|hardware|repro(?:duced|duction)?|smoke|pytest|unit test|lint)\b")


def is_self_project(project):
    path = project.get("path_with_namespace") or ""
    ns = project.get("namespace") or {}
    return path.startswith("dev.bot/") or ns.get("full_path") == "dev.bot"


def is_self_commit(c):
    who = ((c.get("author_name") or "") + " " + (c.get("author_email") or "")).strip()
    return bool(SELF_RE.search(who))


def agent_like_flags(c):
    message = commit_message(c)
    lines = [x for x in message.splitlines() if x.strip()]
    direct = bool(BOT_RE.search((c.get("author_name") or "") + " " + (c.get("author_email") or ""))) or bool(AI_RE.search(message))
    structured = len(lines) >= 4 and len(message) >= 160 and bool(STRUCT_BULLET_RE.search(message) or STRUCT_HEADER_RE.search(message) or STRUCT_VERIFY_RE.search(message))
    return direct, structured


def load_records():
    recs = []
    for f in sorted(RAW.glob("*.json")):
        try:
            d = json.loads(f.read_text())
        except Exception:
            continue
        if d.get("commits_30d") and not is_self_project(d.get("project") or {}) and any(not is_self_commit(c) for c in d["commits_30d"]):
            recs.append(d)
    return recs


VENDOR_SEGMENTS = {"managed_components", "node_modules", "third_party", "vendor", "dependencies", "build", "build_scan_verify", "dist"}


def is_vendor_path(p: str) -> bool:
    low = (p or "").strip("/").lower()
    if low.startswith(".codex_backups/"):
        return False
    return any(seg in VENDOR_SEGMENTS for seg in low.split("/"))


def all_paths(rec):
    paths = set()
    rt = rec.get("root_tree") or []
    if isinstance(rt, list):
        for x in rt:
            if isinstance(x, dict) and x.get("path"):
                paths.add(x["path"])
    for tree in (rec.get("trees") or {}).values():
        if isinstance(tree, list):
            for x in tree:
                if isinstance(x, dict) and x.get("path"):
                    paths.add(x["path"])
    return {p for p in paths if not is_vendor_path(p)}


def commit_message(c):
    return ((c.get("title") or "") + "\n" + (c.get("message") or "")).strip()


def is_merge(c):
    return len(c.get("parent_ids") or []) > 1


def sum_stats(c):
    s = c.get("stats") or {}
    try:
        return int(s.get("total") or 0), int(s.get("additions") or 0), int(s.get("deletions") or 0)
    except Exception:
        return 0, 0, 0


def load_samples(pid):
    f = SAMPLES / f"{pid}.json"
    if not f.exists():
        return []
    try:
        d = json.loads(f.read_text())
        return d if isinstance(d, list) else []
    except Exception:
        return []


def score_repo(rec):
    p = rec["project"]
    pid = int(p["id"])
    path = p.get("path_with_namespace", "")
    ns = p.get("namespace") or {}
    raw_commits30 = rec.get("commits_30d") or []
    raw_commits90 = rec.get("commits_90d") or []
    self_commits_30d = [c for c in raw_commits30 if is_self_commit(c)]
    self_commits_90d = [c for c in raw_commits90 if is_self_commit(c)]
    commits30 = [c for c in raw_commits30 if not is_self_commit(c)]
    commits90 = [c for c in raw_commits90 if not is_self_commit(c)]
    branches = [b for b in (rec.get("branches") or []) if "m5agent" not in (b.get("name") or "").lower()]
    mrs = rec.get("merge_requests_90d") or []
    paths = all_paths(rec)
    sample = [s for s in load_samples(pid) if not SELF_RE.search(str(s.get("author_name") or ""))]

    nonmerge = [c for c in commits30 if not is_merge(c)]
    merges = [c for c in commits30 if is_merge(c)]
    agent_like_all = [c for c in commits30 if any(agent_like_flags(c))]
    direct_agent_all = [c for c in commits30 if agent_like_flags(c)[0]]
    structured_only_all = [c for c in commits30 if (not agent_like_flags(c)[0]) and agent_like_flags(c)[1]]
    agent_like_nonmerge = [c for c in nonmerge if any(agent_like_flags(c))]
    authors = sorted({((c.get("author_name") or "") + "|" + (c.get("author_email") or "")).strip("|") for c in nonmerge if c.get("author_name") or c.get("author_email")})
    agent_auth = [c for c in nonmerge if BOT_RE.search((c.get("author_name") or "") + " " + (c.get("author_email") or ""))]
    ai_msgs = [c for c in commits30 if AI_RE.search(commit_message(c))]
    ai_merges = [c for c in merges if AI_RE.search(commit_message(c))]
    ai_branches_all = [b.get("name", "") for b in branches if AI_BRANCH_RE.search(b.get("name", ""))]
    ai_branch_active = []
    for b in branches:
        if not AI_BRANCH_RE.search(b.get("name", "")):
            continue
        date = ((b.get("commit") or {}).get("committed_date") or "")
        if date >= "2026-07-16T00:00:00+08:00":
            ai_branch_active.append(b.get("name", ""))
    ai_mrs = [m for m in mrs if AI_RE.search(" ".join([str(m.get("title") or ""), str(m.get("description") or ""), str(m.get("source_branch") or "")]))]

    inst = sorted(x for x in paths if AGENT_INSTR_RE.search(x))
    agents_paths = sorted(x for x in paths if x.split("/")[-1].lower() == "agents.md")
    tools = sorted(x for x in paths if TOOL_CONFIG_RE.search(x))
    roles = sorted(x for x in paths if AGENT_ROLE_RE.search(x))
    workflow_files = sorted(x for x in paths if CI_RE.search(x) and (x.startswith(".github/workflows/") or x == ".gitlab-ci.yml"))
    ai_workflow_files = [x for x in workflow_files if AI_WORKFLOW_NAME_RE.search(Path(x).name)]
    artifact_paths = sorted(x for x in paths if AI_ARTIFACT_RE.search(x))
    test_paths = sorted(x for x in paths if TEST_PATH_RE.search(x))
    doc_paths = sorted(x for x in paths if DOC_PATH_RE.search(x))
    fmt_paths = sorted(x for x in paths if FMT_FILE_RE.search(x))
    type_paths = sorted(x for x in paths if TYPE_FILE_RE.search(x))
    lock_paths = sorted(x for x in paths if LOCK_FILE_RE.search(x))

    # Agent readiness (20)
    if inst:
        root_inst = any("/" not in x for x in inst)
        readiness_inst = 8 if root_inst else 5
        if len(inst) >= 2:
            readiness_inst = min(8, readiness_inst + 2)
    else:
        readiness_inst = 0
    readiness_tools = 6 if tools else 0
    readiness_roles = 6 if roles else 0
    readiness = readiness_inst + readiness_tools + readiness_roles

    # Agent execution (30)
    share = (len(agent_auth) / len(nonmerge)) if nonmerge else 0.0
    if len(agent_auth) == 0:
        exec_author = 0
    elif share < 0.10:
        exec_author = 3
    elif share < 0.30:
        exec_author = 6
    elif share < 0.60:
        exec_author = 9
    else:
        exec_author = 12
    if len(ai_branch_active) == 0:
        exec_branch = 0
    elif len(ai_branch_active) == 1:
        exec_branch = 5
    else:
        exec_branch = 8
    if len(ai_msgs) == 0:
        exec_msg = 0
    elif len(ai_msgs) < 5:
        exec_msg = 3
    else:
        exec_msg = 6
    exec_merge = 4 if ai_merges else 0
    execution = min(30, exec_author + exec_branch + exec_msg + exec_merge)

    # AI workflow and automation (20)
    workflow_ai = 8 if ai_workflow_files else 0
    artifact_ai = 6 if artifact_paths else 0
    mr_ai = 6 if ai_mrs else 0
    ai_workflow_score = min(20, workflow_ai + artifact_ai + mr_ai)

    direct_score = readiness + execution + ai_workflow_score

    # Engineering optimization (20)
    ci_points = 6 if workflow_files else (2 if any(x in paths for x in ["Makefile", "CMakeLists.txt", "platformio.ini"]) else 0)
    fmt_points = min(4, (2 if fmt_paths else 0) + (2 if type_paths else 0))
    test_points = 5 if test_paths else 0
    docs_points = 3 if (any(x.lower().endswith("readme.md") for x in paths) and doc_paths) else (2 if any(x.lower().endswith("readme.md") for x in paths) or doc_paths else 0)
    lock_points = 2 if lock_paths else (1 if any(x.lower().endswith("pyproject.toml") or "requirements" in x.lower() for x in paths) else 0)
    engineering = ci_points + fmt_points + test_points + docs_points + lock_points

    # Change quality (10) provisional; rerun after samples for richer signal.
    conventional = sum(1 for c in nonmerge if CONVENTIONAL_RE.search(c.get("title") or ""))
    conv_rate = conventional / len(nonmerge) if nonmerge else 0
    if conv_rate >= 0.5:
        conv_points = 3
    elif conv_rate >= 0.2:
        conv_points = 2
    elif conv_rate > 0:
        conv_points = 1
    else:
        conv_points = 0
    sizes = [sum_stats(c)[0] for c in nonmerge if sum_stats(c)[0] > 0]
    median_size = int(statistics.median(sizes)) if sizes else 0
    max_size = max(sizes) if sizes else 0
    if not sizes:
        size_points = 0
    elif median_size <= 250 and max_size <= 1000:
        size_points = 3
    elif median_size <= 500 and max_size <= 3000:
        size_points = 2
    else:
        size_points = 1
    # Sample-based file categories; defaults conservative.
    code_touch = docs_touch = tests_touch = generated_touch = binary_touch = 0
    for s in sample:
        files = s.get("files") or []
        paths_s = [f.get("new_path") or f.get("old_path") or "" for f in files]
        if any(CODE_RE.search(x) for x in paths_s):
            code_touch += 1
        if any(TEST_PATH_RE.search(x) or "test" in x.lower() for x in paths_s):
            tests_touch += 1
        if any(DOC_PATH_RE.search(x) or x.lower().endswith(".md") for x in paths_s):
            docs_touch += 1
        if any(AI_ARTIFACT_RE.search(x) or "generated" in x.lower() or "dist/" in x.lower() for x in paths_s):
            generated_touch += 1
        if any(BINARY_RE.search(x) for x in paths_s):
            binary_touch += 1
    sample_n = len(sample)
    if sample_n:
        sync_rate = ((tests_touch + docs_touch) / (2 * sample_n)) if code_touch else 0
        sync_points = 2 if sync_rate >= 0.5 else (1 if sync_rate > 0 else 0)
        anomalies = (1 if generated_touch else 0) + (1 if binary_touch else 0)
        anomaly_points = 2 if anomalies == 0 else (1 if anomalies == 1 else 0)
    else:
        sync_points = 1 if any(x.lower().endswith((".md", "readme.md")) for x in paths) else 0
        anomaly_points = 1
    change_quality = min(10, conv_points + size_points + sync_points + anomaly_points)

    total = min(100, direct_score + engineering + change_quality)
    grade = "A" if total >= 35 else "B" if total >= 20 else "C" if total >= 12 else "D"
    direct_evidence = bool(inst or tools or roles or agent_auth or ai_branch_active or ai_msgs or ai_workflow_files or ai_mrs or artifact_paths)
    evidence_reasons = []
    if inst: evidence_reasons.append("agent_instructions")
    if tools: evidence_reasons.append("agent_tool_config")
    if roles: evidence_reasons.append("agent_roles_or_prompts")
    if agent_auth: evidence_reasons.append("agent_author_commits")
    if ai_branch_active: evidence_reasons.append("ai_branch_names")
    if ai_msgs: evidence_reasons.append("ai_commit_messages")
    if ai_workflow_files: evidence_reasons.append("ai_workflow_files")
    if ai_mrs: evidence_reasons.append("ai_merge_request_text")
    if artifact_paths: evidence_reasons.append("ai_artifacts_or_knowledge_paths")
    if direct_evidence:
        evidence_level = "DIRECT"
    elif engineering >= 10 or conv_rate >= 0.5:
        evidence_level = "INDIRECT"
    else:
        evidence_level = "NONE_OBSERVED"
    if direct_evidence and len(commits30) >= 5 and sample_n >= 3:
        confidence = "HIGH"
    elif direct_evidence and (len(commits30) >= 2 or sample_n >= 1):
        confidence = "MEDIUM"
    else:
        confidence = "LOW"

    # 90-day trend: 30d vs average of prior 60d.
    c30 = len(commits30)
    c90 = len(commits90)
    prior60 = max(0, c90 - c30)
    prior_avg = prior60 / 2.0 if prior60 else 0.0
    if c90 == c30 and c30 > 0:
        trend = "NEW_OR_FLAT"
    elif c30 >= prior_avg * 1.5 and c30 > prior_avg:
        trend = "ACCELERATING"
    elif c30 <= prior_avg * 0.5:
        trend = "COOLING"
    else:
        trend = "STEADY"

    return {
        "project_id": pid,
        "project_path": path,
        "namespace": ns.get("full_path", ""),
        "namespace_kind": ns.get("kind", ""),
        "default_branch": p.get("default_branch", ""),
        "visibility": p.get("visibility", ""),
        "commits_30d": c30,
        "commits_90d": c90,
        "prior_60d": prior60,
        "prior_60d_monthly_avg": round(prior_avg, 2),
        "trend": trend,
        "merge_commits_30d": len(merges),
        "nonmerge_commits_30d": len(nonmerge),
        "self_commits_removed_30d": len(self_commits_30d),
        "self_commits_removed_90d": len(self_commits_90d),
        "has_root_agents_md": "AGENTS.md" in paths,
        "has_any_agents_md": bool(agents_paths),
        "agents_md_paths": ";".join(agents_paths),
        "agent_like_commits_all": len(agent_like_all),
        "direct_agent_commits_all": len(direct_agent_all),
        "structured_only_commits_all": len(structured_only_all),
        "agent_like_commits_nonmerge": len(agent_like_nonmerge),
        "agent_like_pct_all": round(100 * len(agent_like_all) / len(commits30), 1) if commits30 else 0.0,
        "direct_agent_pct_all": round(100 * len(direct_agent_all) / len(commits30), 1) if commits30 else 0.0,
        "structured_only_pct_all": round(100 * len(structured_only_all) / len(commits30), 1) if commits30 else 0.0,
        "no_agent_like_commits": len(agent_like_all) == 0,
        "authors_30d": len(authors),
        "agent_author_commits": len(agent_auth),
        "ai_message_commits": len(ai_msgs),
        "ai_merge_commits": len(ai_merges),
        "ai_branch_count": len(ai_branch_active),
        "ai_branch_names": ";".join(sorted(set(ai_branch_active))),
        "ai_branch_names_all": ";".join(sorted(set(ai_branches_all))),
        "ai_mr_mentions": len(ai_mrs),
        "agent_instructions": ";".join(inst),
        "agent_tool_configs": ";".join(tools),
        "agent_roles": ";".join(roles),
        "ai_workflow_files": ";".join(ai_workflow_files),
        "artifact_paths": ";".join(artifact_paths[:12]),
        "ci_files": ";".join(workflow_files[:12]),
        "test_signals": ";".join(test_paths[:12]),
        "docs_signals": ";".join(doc_paths[:12]),
        "formatter_signals": ";".join(fmt_paths),
        "typecheck_signals": ";".join(type_paths),
        "lock_signals": ";".join(lock_paths),
        "conventional_commits": conventional,
        "conventional_pct": round(conv_rate * 100, 1),
        "signoff_commits": sum(1 for c in nonmerge if "Signed-off-by:" in (c.get("message") or "")),
        "signoff_pct": round(100 * sum(1 for c in nonmerge if "Signed-off-by:" in (c.get("message") or "")) / len(nonmerge), 1) if nonmerge else 0.0,
        "median_commit_lines": median_size,
        "max_commit_lines": max_size,
        "sample_count": sample_n,
        "sample_code_commits": code_touch,
        "sample_test_commits": tests_touch,
        "sample_doc_commits": docs_touch,
        "sample_generated_commits": generated_touch,
        "sample_binary_commits": binary_touch,
        "score_agent_readiness": readiness,
        "score_agent_execution": execution,
        "score_ai_workflow": ai_workflow_score,
        "direct_ai_score": direct_score,
        "score_engineering": engineering,
        "score_change_quality": change_quality,
        "total_score": total,
        "grade": grade,
        "evidence_level": evidence_level,
        "confidence": confidence,
        "direct_evidence": direct_evidence,
        "evidence_reasons": ";".join(evidence_reasons),
        "recommendation": recommendation(evidence_level, readiness, execution, ai_workflow_score, engineering, change_quality, median_size),
    }


def recommendation(evidence_level, readiness, execution, workflow, engineering, quality, median_size=0):
    if median_size > 10000:
        return "提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。"
    if median_size > 1000:
        return "提交粒度偏大；建议按功能拆分，并同步测试或文档，降低 review 和回滚成本。"
    if evidence_level == "NONE_OBSERVED" and readiness == 0:
        return "先补 AGENTS.md/CLAUDE.md 与 agent 分支约定；再把 CI、测试和提交规范作为后续观察项。"
    if execution == 0:
        return "已有 AI 适配线索但没有可验证执行证据；试点 AI 分支、trailer 或 agent 作者标记。"
    if engineering < 8:
        return "AI 协作信号存在，但 CI/测试/文档基础薄弱；优先补最小可运行检查。"
    if quality < 5:
        return "建议收紧提交粒度和变更说明，要求代码改动同步测试或文档证据。"
    if workflow < 6:
        return "把已有 AI 使用固化为 workflow、prompt 或 MR 说明，提升可追溯性。"
    return "AI 证据和工程基础较完整；维持分支/trailer 约定并持续用测试和验证证据约束提交。"


def person_metrics(records, repo_metrics):
    repo_by_id = {r["project_id"]: r for r in repo_metrics}
    people = {}
    for rec in records:
        p = rec["project"]
        pid = int(p["id"])
        for c in rec.get("commits_30d") or []:
            if is_merge(c):
                continue
            name = (c.get("author_name") or "").strip()
            email = (c.get("author_email") or "").strip().lower()
            if not name and not email:
                continue
            if SELF_RE.search(name + " " + email):
                continue
            key = name.lower() if name else email
            person = people.setdefault(key, {
                "key": key,
                "display_name": name or email,
                "emails": set(),
                "commits": 0,
                "repos": set(),
                "ai_message_commits": 0,
                "conventional_commits": 0,
                "signoff_commits": 0,
                "sizes": [],
                "repo_ids": set(),
            })
            person["emails"].add(email)
            person["commits"] += 1
            person["repos"].add(pid)
            person["repo_ids"].add(pid)
            if AI_RE.search(commit_message(c)):
                person["ai_message_commits"] += 1
            if CONVENTIONAL_RE.search(c.get("title") or ""):
                person["conventional_commits"] += 1
            if "Signed-off-by:" in (c.get("message") or ""):
                person["signoff_commits"] += 1
            size = sum_stats(c)[0]
            if size:
                person["sizes"].append(size)
    # Branch associations are added to the author email of the branch tip when available.
    for rec in records:
        pid = int(rec["project"]["id"])
        for b in rec.get("branches") or []:
            if not AI_BRANCH_RE.search(b.get("name") or ""):
                continue
            cm = b.get("commit") or {}
            email = (cm.get("author_email") or "").strip().lower()
            if not email:
                continue
            branch_name = (cm.get("author_name") or "").strip().lower()
            key = branch_name or email
            person = people.setdefault(key, {
                "key": key,
                "display_name": cm.get("author_name") or email,
                "emails": {email},
                "commits": 0,
                "repos": set(),
                "ai_message_commits": 0,
                "conventional_commits": 0,
                "signoff_commits": 0,
                "sizes": [],
                "repo_ids": set(),
            })
            person.setdefault("ai_branch_repos", set()).add(pid)
    out = []
    for person in people.values():
        if person["commits"] < 3:
            continue
        is_agent = bool(BOT_RE.search(person["display_name"] + " " + person["key"]))
        conv = person["conventional_commits"] / person["commits"] if person["commits"] else 0
        sign = person["signoff_commits"] / person["commits"] if person["commits"] else 0
        med = int(statistics.median(person["sizes"])) if person["sizes"] else 0
        ai_branch_repos = len(person.get("ai_branch_repos", set()))
        direct = min(70, round(25 * min(1, person["ai_message_commits"] / max(1, person["commits"])) + 15 * min(1, ai_branch_repos) + 20 * min(1, person["ai_message_commits"] / 5) + 10 * min(1, len([rid for rid in person["repo_ids"] if repo_by_id.get(rid, {}).get("direct_evidence")]) / max(1, len(person["repo_ids"])))))
        hygiene = min(30, round(10 * conv + 5 * sign + 5 * (1 if med and med <= 500 else 0) + 10 * min(1, person["commits"] / 10)))
        total = min(100, direct + hygiene)
        if is_agent:
            ptype = "agent"
        else:
            ptype = "human"
        out.append({
            "person_id": hashlib.sha1(person["key"].encode()).hexdigest()[:12],
            "display_name": person["display_name"],
            "person_type": ptype,
            "nonmerge_commits_30d": person["commits"],
            "active_repos_30d": len(person["repos"]),
            "ai_message_commits_30d": person["ai_message_commits"],
            "ai_branch_repos_30d": ai_branch_repos,
            "repos_with_direct_ai_evidence": len([rid for rid in person["repo_ids"] if repo_by_id.get(rid, {}).get("direct_evidence")]),
            "conventional_pct": round(conv * 100, 1),
            "signoff_pct": round(sign * 100, 1),
            "median_commit_lines": med,
            "direct_ai_score": direct,
            "engineering_hygiene_score": hygiene,
            "ai_collaboration_score": total,
            "grade": "A" if total >= 35 else "B" if total >= 20 else "C" if total >= 12 else "D",
        })
    out.sort(key=lambda x: (x["person_type"] != "human", -x["ai_collaboration_score"], -x["nonmerge_commits_30d"], x["display_name"]))
    return out


def sample_plan(metrics):
    # Direct evidence, high activity, or anomalous commits.
    top_ids = {r["project_id"] for r in sorted(metrics, key=lambda x: (-x["commits_30d"], x["project_path"]))[:10]}
    plan = {}
    for r in metrics:
        pid = r["project_id"]
        rec = next((x for x in RECORDS if int(x["project"]["id"]) == pid), None)
        if not rec:
            continue
        commits = [c for c in rec.get("commits_30d") or [] if not is_merge(c)]
        commits = sorted(commits, key=lambda c: (int((c.get("committed_date") or "0")[:4] or 0), c.get("committed_date") or ""))
        samples = []
        if r["direct_evidence"] or pid in top_ids or r["commits_30d"] <= 3 or r["median_commit_lines"] > 1000:
            limit = 5 if (r["direct_evidence"] or pid in top_ids) else 3
            # Prefer AI-message/agent commits, then largest, then recent, then oldest.
            pool = commits[:]
            priority = []
            for c in pool:
                if AI_RE.search(commit_message(c)):
                    priority.append(c)
            for c in sorted(pool, key=lambda c: -sum_stats(c)[0]):
                if c not in priority:
                    priority.append(c)
            for c in sorted(pool, key=lambda c: c.get("committed_date") or "", reverse=True):
                if c not in priority:
                    priority.append(c)
            for c in pool:
                if c not in priority:
                    priority.append(c)
            seen = set()
            for c in priority:
                sha = c.get("id") or c.get("short_id")
                if sha and sha not in seen:
                    samples.append({"sha": sha, "title": c.get("title") or "", "committed_date": c.get("committed_date") or "", "author_name": c.get("author_name") or "", "stats": c.get("stats") or {}})
                    seen.add(sha)
                if len(samples) >= limit:
                    break
        if samples:
            plan[str(pid)] = samples
    (OUT / "sample-plan.json").write_text(json.dumps(plan, ensure_ascii=False, indent=2))
    return plan


def write_csv(path, rows):
    if not rows:
        path.write_text("", encoding="utf-8-sig")
        return
    fields = list(rows[0].keys())
    with path.open("w", newline="", encoding="utf-8-sig") as f:
        w = csv.DictWriter(f, fieldnames=fields, lineterminator="\n")
        w.writeheader()
        w.writerows(rows)


if __name__ == "__main__":
    RECORDS = load_records()
    metrics = [score_repo(r) for r in RECORDS]
    metrics.sort(key=lambda x: (-x["total_score"], -x["commits_30d"], x["project_path"]))
    plan = sample_plan(metrics)
    people = person_metrics(RECORDS, metrics)
    (OUT / "repo-metrics.json").write_text(json.dumps(metrics, ensure_ascii=False, indent=2))
    (OUT / "people-metrics.json").write_text(json.dumps(people, ensure_ascii=False, indent=2))
    write_csv(OUT / "repo-ai-metrics.csv", metrics)
    write_csv(OUT / "people-ai-metrics.csv", people)
    print(json.dumps({
        "repos": len(metrics),
        "personal": sum(1 for r in metrics if r["namespace_kind"] == "user"),
        "group": sum(1 for r in metrics if r["namespace_kind"] == "group"),
        "commits_30d": sum(r["commits_30d"] for r in metrics),
        "direct_repos": sum(1 for r in metrics if r["direct_evidence"]),
        "sample_repos": len(plan),
        "sample_commits": sum(len(v) for v in plan.values()),
        "people": len(people),
        "human_people": sum(1 for r in people if r["person_type"] == "human"),
        "agent_people": sum(1 for r in people if r["person_type"] == "agent"),
        "grade_counts": {g: sum(1 for r in metrics if r["grade"] == g) for g in "ABCD"},
    }, ensure_ascii=False, indent=2))
