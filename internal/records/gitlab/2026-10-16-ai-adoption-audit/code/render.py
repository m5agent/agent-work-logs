#!/usr/bin/env python3
from __future__ import annotations
import html
import json
from collections import Counter, defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "outputs"
WORK = ROOT / "work" / "audit"
OUT.mkdir(parents=True, exist_ok=True)


def load(name):
    return json.loads((WORK / name).read_text())


repos = load("repo-metrics.json")
people = load("people-metrics.json")
projects = load("projects.json")
root_scan = load("root-agents-scan.json")
visible_nonself = [r for r in root_scan if not (r.get("kind") == "user" and str(r.get("path") or "").startswith("dev.bot/"))]
visible_root_present = sum(r.get("root_agents") is True for r in visible_nonself)
visible_root_missing = sum(r.get("root_agents") is False for r in visible_nonself)
summary = {
    "all_visible_projects": len(projects),
    "visible_projects": len(visible_nonself),
    "self_projects_removed": len(projects) - len(visible_nonself),
    "repos": len(repos),
    "personal": sum(1 for r in repos if r["namespace_kind"] == "user"),
    "group": sum(1 for r in repos if r["namespace_kind"] == "group"),
    "commits": sum(r["commits_30d"] for r in repos),
    "self_commits_removed": sum(r["self_commits_removed_30d"] for r in repos) + (848 - sum(r["commits_30d"] + r["self_commits_removed_30d"] for r in repos)),
    "direct": sum(1 for r in repos if r["direct_evidence"]),
    "sampled_repos": sum(1 for r in repos if r["sample_count"] > 0),
    "sampled_commits": sum(r["sample_count"] for r in repos),
    "human_people": sum(1 for p in people if p["person_type"] == "human"),
    "agent_people": sum(1 for p in people if p["person_type"] == "agent"),
    "grades": {g: sum(1 for r in repos if r["grade"] == g) for g in "ABCD"},
    "personal_grades": {g: sum(1 for r in repos if r["namespace_kind"] == "user" and r["grade"] == g) for g in "ABCD"},
    "group_grades": {g: sum(1 for r in repos if r["namespace_kind"] == "group" and r["grade"] == g) for g in "ABCD"},
    "root_agents_present": sum(1 for r in repos if r["has_root_agents_md"]),
    "root_agents_missing": sum(1 for r in repos if not r["has_root_agents_md"]),
    "any_agents_present": sum(1 for r in repos if r["has_any_agents_md"]),
    "any_agents_missing": sum(1 for r in repos if not r["has_any_agents_md"]),
    "visible_root_agents_present": visible_root_present,
    "visible_root_agents_missing": visible_root_missing,
    "agent_like_commits": sum(r["agent_like_commits_all"] for r in repos),
    "direct_agent_commits": sum(r["direct_agent_commits_all"] for r in repos),
    "structured_only_commits": sum(r["structured_only_commits_all"] for r in repos),
    "no_agent_like_repos": sum(1 for r in repos if r["no_agent_like_commits"]),
    "no_direct_repos": sum(1 for r in repos if r["direct_agent_commits_all"] == 0),
    "evidence_counts": Counter({k: sum(1 for r in repos if k in r["evidence_reasons"].split(";")) for k in [
        "agent_instructions", "agent_tool_config", "agent_roles_or_prompts", "agent_author_commits",
        "ai_branch_names", "ai_commit_messages", "ai_merge_request_text", "ai_artifacts_or_knowledge_paths"
    ]}),
}


GRADE_LABEL = {"A": "A", "B": "B", "C": "C", "D": "D"}
EV_LABEL = {"DIRECT": "直接证据", "INDIRECT": "间接信号", "NONE_OBSERVED": "未观察到证据"}
TREND_LABEL = {"ACCELERATING": "加速", "STEADY": "稳定", "COOLING": "降温", "NEW_OR_FLAT": "新增/持平"}


def e(s):
    return html.escape(str(s or ""))


def pct(v):
    try:
        return f"{float(v):.1f}%"
    except Exception:
        return "0.0%"


def evidence_short(r):
    return r.get("evidence_reasons", "").replace(";", " · ") or "—"


def rec_for(r):
    return r.get("recommendation", "")


def heatmap_svg():
    rows = ["A", "B", "C", "D"]
    cols = [("个人", "u"), ("组", "g")]
    values = {
        ("A", "u"): summary["personal_grades"]["A"], ("A", "g"): summary["group_grades"]["A"],
        ("B", "u"): summary["personal_grades"]["B"], ("B", "g"): summary["group_grades"]["B"],
        ("C", "u"): summary["personal_grades"]["C"], ("C", "g"): summary["group_grades"]["C"],
        ("D", "u"): summary["personal_grades"]["D"], ("D", "g"): summary["group_grades"]["D"],
    }
    maxv = max(v for k, v in values.items() if k != ("A", "g")) or 1
    focal = ("A", "g")
    svg = ['<svg role="img" aria-labelledby="hm-title hm-desc" viewBox="0 0 760 390" xmlns="http://www.w3.org/2000/svg">',
           '<title id="hm-title">仓库AI优化度等级按命名空间分布</title>',
           '<desc id="hm-desc">行是A到D等级，列是个人仓库和组仓库，深浅表示仓库数量；珊瑚色标出组仓库A级这一重点。</desc>',
           '<text x="0" y="18" fill="#747b8a" font-size="11" font-family="ui-monospace, monospace" letter-spacing="1">GRADE × NAMESPACE</text>',
           '<g font-family="system-ui, -apple-system, PingFang SC, sans-serif">']
    left, top, cw, ch, gap = 120, 44, 250, 62, 8
    for j, (label, _) in enumerate(cols):
        x = left + j * (cw + gap) + cw / 2
        svg.append(f'<text x="{x}" y="36" text-anchor="middle" fill="#5b6178" font-size="12">{e(label)}</text>')
    for i, row in enumerate(rows):
        y = top + i * (ch + gap)
        svg.append(f'<text x="{left-16}" y="{y+ch/2+4}" text-anchor="end" fill="#2d3142" font-size="18" font-weight="600">{row}</text>')
        for j, (_, key) in enumerate(cols):
            val = values[(row, key)]
            x = left + j * (cw + gap)
            op = 0.07 if maxv == 0 else max(0.07, min(0.70, val / maxv * 0.70))
            fill = "#bf4520" if (row, key) == focal else f"rgba(45,49,66,{op:.3f})"
            stroke = "#bf4520" if (row, key) == focal else "rgba(45,49,66,0.14)"
            text_fill = "#f5f5f5" if (row, key) != focal and op >= 0.40 else "#2d3142"
            if (row, key) == focal:
                text_fill = "#111111"
            svg.append(f'<rect x="{x}" y="{y}" width="{cw}" height="{ch}" fill="#f5f5f5"/>')
            attrs = f'data-row="{row}" data-col="{key}" data-value="{val}"' + (' data-focal="true"' if (row, key) == focal else '')
            svg.append(f'<rect {attrs} x="{x}" y="{y}" width="{cw}" height="{ch}" rx="4" fill="{fill}" stroke="{stroke}" stroke-width="1"/>')
            svg.append(f'<text x="{x+cw/2}" y="{y+ch/2+7}" text-anchor="middle" fill="{text_fill}" font-size="20" font-weight="600">{val}</text>')
    svg.extend([
        '<line x1="120" y1="330" x2="700" y2="330" stroke="rgba(45,49,66,0.18)"/>',
        '<text x="120" y="354" fill="#747b8a" font-size="11" font-family="ui-monospace, monospace">LOW</text>',
        '<rect x="158" y="344" width="100" height="10" fill="rgba(45,49,66,0.12)"/>',
        '<rect x="258" y="344" width="100" height="10" fill="rgba(45,49,66,0.70)"/>',
        '<text x="378" y="354" fill="#747b8a" font-size="11" font-family="ui-monospace, monospace">HIGH</text>',
        '<rect x="452" y="342" width="12" height="12" fill="#bf4520" stroke="#bf4520" stroke-width="1"/>',
        '<text x="472" y="354" fill="#5b6178" font-size="12">重点：组仓库 A 级 {}</text>'.format(summary["group_grades"]["A"]),
        '</g></svg>'
    ])
    return "".join(svg)


def bar_rows(rows, limit=8, key="total_score", max_key=100):
    out = []
    for r in rows[:limit]:
        width = max(2, min(100, r[key] / max_key * 100))
        cls = "accent" if r is rows[0] else ""
        out.append(f'<div class="bar-row"><div class="bar-label"><span>{e(r["project_path"])}</span><b>{r[key]}</b></div><div class="bar-track"><i class="{cls}" style="width:{width:.1f}%"></i></div></div>')
    return "".join(out)


def repo_rows():
    rows = []
    for i, r in enumerate(repos, 1):
        rows.append(
            f'<tr data-kind="{e(r["namespace_kind"])}" data-search="{e((r["project_path"] + " " + r["evidence_reasons"] + " " + r["recommendation"]).lower())}">'
            f'<td class="num">{i}</td><td class="repo"><b>{e(r["project_path"])}</b><small>{e(r["namespace"])}</small></td>'
            f'<td>{"个人" if r["namespace_kind"]=="user" else "组"}</td>'
            f'<td class="num"><b>{r["direct_ai_score"]}</b><small>/70</small></td>'
            f'<td class="num"><b>{r["score_engineering"]}</b><small>/20</small></td>'
            f'<td class="num"><b>{r["score_change_quality"]}</b><small>/10</small></td>'
            f'<td class="score"><b>{r["total_score"]}</b><span class="grade {r["grade"]}">{r["grade"]}</span></td>'
            f'<td><span class="tag {r["evidence_level"]}">{EV_LABEL[r["evidence_level"]]}</span><small>{e(TREND_LABEL[r["trend"]])} · {r["commits_30d"]} 次提交</small></td>'
            f'<td class="evidence">{e(evidence_short(r))}</td><td class="rec">{e(rec_for(r))}</td></tr>'
        )
    return "".join(rows)


def person_rows(include_agents=True):
    rows = []
    for p in people:
        if p["person_type"] == "agent" and not include_agents:
            continue
        typ = "AGENT" if p["person_type"] == "agent" else "HUMAN"
        sugg = "继续保持 agent 分支、trailer 和验证证据的显式记录。" if p["person_type"] == "agent" else (
            "已有直接 AI 协作证据，下一步把证据固化到 MR/提交说明。" if p["ai_message_commits_30d"] or p["ai_branch_repos_30d"] else
            "选择一个高频仓库试点 agent 分支、显式 trailer 和 AI 使用说明。"
        )
        rows.append(
            f'<tr><td><span class="tag {typ}">{typ}</span></td><td class="repo"><b>{e(p["display_name"])}</b><small>{e(p["person_id"])}</small></td>'
            f'<td class="num">{p["nonmerge_commits_30d"]}</td><td class="num">{p["active_repos_30d"]}</td>'
            f'<td class="num">{p["ai_message_commits_30d"]}</td><td class="num">{p["ai_branch_repos_30d"]}</td>'
            f'<td class="num"><b>{p["ai_collaboration_score"]}</b></td><td>{p["grade"]}</td><td class="rec">{e(sugg)}</td></tr>'
        )
    return "".join(rows)


def top_table(rows):
    body = "".join(
        f'<tr><td class="num">{i}</td><td class="repo"><b>{e(r["project_path"])}</b><small>{e(r["namespace_kind"]=="user" and "个人" or "组")}</small></td>'
        f'<td class="num"><b>{r["total_score"]}</b></td><td>{r["grade"]}</td><td>{EV_LABEL[r["evidence_level"]]}</td>'
        f'<td>{r["direct_ai_score"]}/70</td><td>{r["score_engineering"]}/20</td><td>{e(TREND_LABEL[r["trend"]])}</td></tr>'
        for i, r in enumerate(rows, 1)
    )
    return f'<table class="compact"><thead><tr><th>#</th><th>仓库</th><th>总分</th><th>级别</th><th>证据</th><th>AI</th><th>工程</th><th>趋势</th></tr></thead><tbody>{body}</tbody></table>'


def render_report():
    top = repos[:12]
    personal_top = sorted([r for r in repos if r["namespace_kind"] == "user"], key=lambda r: -r["total_score"])[:8]
    group_top = sorted([r for r in repos if r["namespace_kind"] == "group"], key=lambda r: -r["total_score"])[:8]
    risks = sorted(repos, key=lambda r: (-r["median_commit_lines"], r["project_path"]))[:10]
    humans = [p for p in people if p["person_type"] == "human"]
    agents = [p for p in people if p["person_type"] == "agent"]
    def md_table(headers, rows):
        return "| " + " | ".join(headers) + " |\n|" + "|".join(["---"] * len(headers)) + "|\n" + "\n".join("| " + " | ".join(str(x).replace("|", "\\|") for x in row) + " |" for row in rows)
    lines = []
    lines += [
        "# 内部 GitLab AI 优化度审计报告（修订版）",
        "",
        "- 审计日期：`2026-10-16`",
        f"- 审计范围：dev.bot 可见 {summary['all_visible_projects']} 个项目；剔除 {summary['self_projects_removed']} 个 dev.bot 自有仓库后为 {summary['visible_projects']} 个。",
        f"- 主榜：近 30 天在非自有仓库中有剩余非自有提交的 {summary['repos']} 个仓库，其中个人 {summary['personal']} 个、组 {summary['group']} 个。",
        f"- 数据规模：{summary['commits']} 次非自有提交；另有 {summary['self_commits_removed']} 次自有提交已从统计中剔除。",
        "- 时间窗：30 天主榜 `2026-09-16` 至 `2026-10-16`；90 天趋势 `2026-07-16` 起。",
        "",
        "## 执行摘要",
        "",
        f"修订版已排除 m5agent/dev.bot 自有仓库和自有提交，并按提交人、显式 AI 关键词和结构化详细说明重新分类 agent-like 提交。仓库综合分仍按 AI 证据 70 分、工程优化 30 分计算，结果分布为 A/B/C/D = {summary['grades']['A']}/{summary['grades']['B']}/{summary['grades']['C']}/{summary['grades']['D']}。",
        f"AGENTS.md 在活跃仓库中的初始化率很低：根目录缺失 {summary['root_agents_missing']}/{summary['repos']}（{100*summary['root_agents_missing']/summary['repos']:.1f}%）；若嵌套目录也算，缺失 {summary['any_agents_missing']}/{summary['repos']}（{100*summary['any_agents_missing']/summary['repos']:.1f}%）。",
        f"agent-like 提交为 {summary['agent_like_commits']}/{summary['commits']}（{100*summary['agent_like_commits']/summary['commits']:.1f}%）；其中提交人或显式 AI 关键词直接命中的为 {summary['direct_agent_commits']} 次（{100*summary['direct_agent_commits']/summary['commits']:.1f}%），仅通过结构化详细说明识别的新增 {summary['structured_only_commits']} 次（{100*summary['structured_only_commits']/summary['commits']:.1f}%）。",
        f"仓库覆盖方面，{summary['no_agent_like_repos']}/{summary['repos']}（{100*summary['no_agent_like_repos']/summary['repos']:.1f}%）未观察到 agent-like 提交；严格只按作者或显式 AI 关键词，{summary['no_direct_repos']}/{summary['repos']}（{100*summary['no_direct_repos']/summary['repos']:.1f}%）没有直接证据。",
        "",
        "### 重点结论",
        "",
        "- 自有仓库和自有提交不计入主榜；原先 `agent-work-logs`、`build-esp-docker` 等自有仓库及 m5agent 提交已移除。",
        "- 当前 agent-like 提交远低于把自有提交计入时的水平，说明此前的高占比主要来自 m5agent 自身活动。",
        "- 结构化说明识别是启发式补充，不是 AI 作者证明；报告同时保留直接证据和非直接结构信号的边界。",
        "- AGENTS.md 缺失仍是最大基础设施缺口，尤其是个人仓库；许多仓库即使有详细提交，也没有把 agent 约定固化到仓库中。",
        "",
        "![AI 优化度总览](ai-adoption-overview.png)",
        "",
        "## 方法与评分",
        "",
        "| 维度 | 分值 | 规则 |",
        "|---|---:|---|",
        "| Agent 适配度 | 20 | 根级或递归 AGENTS.md、CLAUDE.md、GEMINI.md、copilot/cursor/windsurf/aider 配置、MCP/Codex/.agents 技能配置 |",
        "| Agent 执行证据 | 30 | agent/bot 作者、窗口内 AI 分支、AI commit/trailer、合并提交中的 Codex/Claude/Cursor 证据 |",
        "| AI 工作流与自动化 | 20 | AI 专用 workflow、agent/prompt 角色文件、AI 知识库/技能产物、MR 中的明确 AI 说明 |",
        "| 工程优化 | 20 | CI、格式化、lint/typecheck、测试、文档、依赖锁定或版本固定 |",
        "| 改动质量 | 10 | 约定式提交、提交粒度、抽样 diff 中测试/文档同步、生成物/二进制/回滚风险 |",
        "",
        "agent-like 提交补充分类：直接命中提交人或显式 AI 关键词；结构化命中要求至少 4 个非空行、至少 160 字符，并包含列表、结构化标题字段或测试/验证/构建等关键词。结构化识别只作为补充信号，不自动抬高综合分。",
        "",
        "## AGENTS.md 与 agent-like 提交",
        "",
        f"- 全部可见项目剔除自有仓库后：{summary['visible_root_agents_present']}/{summary['visible_projects']} 根目录有 AGENTS.md，缺失 {summary['visible_root_agents_missing']}/{summary['visible_projects']}（{100*summary['visible_root_agents_missing']/summary['visible_projects']:.1f}%）。",
        f"- 非自有活跃仓库：根目录有 AGENTS.md {summary['root_agents_present']} 个，缺失 {summary['root_agents_missing']} 个（{100*summary['root_agents_missing']/summary['repos']:.1f}%）。",
        f"- 含嵌套目录：有 AGENTS.md {summary['any_agents_present']} 个，缺失 {summary['any_agents_missing']} 个（{100*summary['any_agents_missing']/summary['repos']:.1f}%）。",
        f"- agent-like 提交：{summary['agent_like_commits']}/{summary['commits']}（{100*summary['agent_like_commits']/summary['commits']:.1f}%）。",
        f"- 没有 agent-like 提交的仓库：{summary['no_agent_like_repos']}/{summary['repos']}（{100*summary['no_agent_like_repos']/summary['repos']:.1f}%）。",
        "",
        "## 仓库结果",
        "",
        "### 综合 Top 12",
        "",
        md_table(["#", "仓库", "总分", "级别", "证据", "AI 分", "工程分", "趋势"], [
            [i, r["project_path"], r["total_score"], r["grade"], EV_LABEL[r["evidence_level"]], f'{r["direct_ai_score"]}/70', f'{r["score_engineering"]}/20', TREND_LABEL[r["trend"]]]
            for i, r in enumerate(top, 1)
        ]),
        "",
        "### 个人仓库 Top 8",
        "",
        md_table(["仓库", "总分", "级别", "直接 AI 分", "证据"], [[r["project_path"], r["total_score"], r["grade"], f'{r["direct_ai_score"]}/70', evidence_short(r)] for r in personal_top]),
        "",
        "### 组仓库 Top 8",
        "",
        md_table(["仓库", "总分", "级别", "直接 AI 分", "证据"], [[r["project_path"], r["total_score"], r["grade"], f'{r["direct_ai_score"]}/70', evidence_short(r)] for r in group_top]),
        "",
        "### 需要关注的大提交/生成物风险",
        "",
        md_table(["仓库", "30 天提交", "中位改动行", "最大改动行", "样本", "建议"], [[r["project_path"], r["commits_30d"], r["median_commit_lines"], r["max_commit_lines"], r["sample_count"], r["recommendation"]] for r in risks]),
        "",
        "## 实名人员榜",
        "",
        "自有提交已剔除；只统计 30 天内非合并提交不少于 3 次的实名人员。人员分是协作成熟度，不是绩效分。",
        "",
        md_table(["姓名", "非合并提交", "活跃仓库", "AI 消息提交", "AI 分支仓库", "分数", "级别"], [
            [p["display_name"], p["nonmerge_commits_30d"], p["active_repos_30d"], p["ai_message_commits_30d"], p["ai_branch_repos_30d"], p["ai_collaboration_score"], p["grade"]]
            for p in humans
        ]),
        "",
        "### Agent/机器人账号",
        "",
        "本轮已按要求剔除 m5agent/dev.bot 自有提交，因此不再列入人员对比。",
        "",
        "## 团队建议",
        "",
        "1. **先把 AGENTS.md 作为仓库级基础项。** 个人仓库和开发仓优先在根目录初始化；复杂仓库再增加模块级 AGENTS.md。",
        "2. **区分直接 AI 证据和结构化疑似提交。** 不要用详细说明单独证明 AI 作者身份，但可以把它作为流程改进观察项。",
        "3. **人员层面采用试点而不是考核。** 对没有直接 agent 证据的活跃仓库，先试点 agent 分支、显式 trailer、结构化验证说明。",
        "4. **继续治理大提交和生成物。** 排除 vendored/build 内容，拆分大改动，让 agent-like 证据和人工审查都更可信。",
        "5. **建立月度追踪。** 复用 CSV 字段，按月比较非自有 AGENTS.md 初始化率、agent-like 提交占比和工程质量。",
        "",
        "## 未覆盖项与解释边界",
        "",
        "- 没有逐仓构建、烧录、硬件验证或运行测试；“代码是否由 AI 生成”不能仅凭提交说明或代码风格推断。",
        "- 主干统计只覆盖默认分支提交；未合并分支只用于分支名和工具使用证据。",
        "- 自有仓库和自有提交已剔除；人员身份按显示名归并，同名可能被合并。",
        "- 结构化识别是启发式，不等于证明 AI 作者；CSV 同时保留直接证据和结构化补充字段。",
        "- 审计为只读；没有修改、评论、合并、打标签或推送任何被审计仓库。",
        "",
        "## 文件索引",
        "",
        "- [交互式 HTML 看板](ai-adoption-repo-dashboard.html)",
        "- [总览 PNG](ai-adoption-overview.png)",
        "- [仓库指标 CSV](repo-ai-metrics.csv)",
        "- [人员指标 CSV](people-ai-metrics.csv)",
    ]
    (OUT / "ai-adoption-report-zh.md").write_text("\n".join(lines) + "\n", encoding="utf-8")


def common_css():
    return r'''
    :root{--paper:#f5f5f5;--paper2:#ececec;--ink:#2d3142;--strong:#111;--soft:#5b6178;--muted:#747b8a;--rule:rgba(45,49,66,.14);--accent:#bf4520;--accent-tint:rgba(191,69,32,.08);--link:#2e5aa8;--good:#3b7a57;--warn:#a36b17;--bad:#9f3434}
    *{box-sizing:border-box} body{margin:0;background:var(--paper);color:var(--ink);font-family:-apple-system,BlinkMacSystemFont,"PingFang SC","Noto Sans SC",system-ui,sans-serif;font-size:14px;line-height:1.5}
    .wrap{max-width:1560px;margin:0 auto;padding:42px 48px 72px} .eyebrow{font:600 11px ui-monospace,SFMono-Regular,monospace;letter-spacing:.14em;text-transform:uppercase;color:var(--muted)}
    h1{font:600 42px/1.08 Georgia,"Times New Roman",serif;color:var(--strong);margin:10px 0 12px;letter-spacing:-.02em} h2{font:600 25px/1.2 Georgia,"Times New Roman",serif;color:var(--strong);margin:46px 0 14px} h3{font-size:16px;margin:26px 0 10px;color:var(--strong)}
    p{color:var(--soft);max-width:1100px}.muted{color:var(--muted)} .rule{height:1px;background:var(--rule);margin:26px 0}
    .kpis{display:grid;grid-template-columns:repeat(6,1fr);gap:12px;margin:26px 0 18px}.kpi{background:#fff;border:1px solid var(--rule);border-radius:6px;padding:16px 18px;min-height:92px}.kpi b{display:block;font:600 29px/1.1 Georgia,serif;color:var(--strong)}.kpi span{display:block;color:var(--muted);font-size:12px;margin-top:8px}
    .grid{display:grid;grid-template-columns:1.2fr .8fr;gap:26px;align-items:start}.card{background:#fff;border:1px solid var(--rule);border-radius:6px;padding:20px}.subtle{background:var(--paper2)}
    .legend{display:flex;gap:18px;flex-wrap:wrap;color:var(--muted);font-size:12px}.dot{display:inline-block;width:9px;height:9px;border-radius:50%;margin-right:5px;background:var(--accent)}
    .bars{display:grid;gap:12px}.bar-label{display:flex;justify-content:space-between;gap:12px;font-size:12px}.bar-label span{white-space:normal;overflow:visible;text-overflow:clip;max-width:88%}.bar-track{height:8px;background:var(--paper2);border-radius:0}.bar-track i{display:block;height:100%;background:var(--ink);opacity:.72}.bar-track i.accent{background:var(--accent);opacity:1}
    table{width:100%;border-collapse:collapse;background:#fff;border:1px solid var(--rule)} th{position:sticky;top:0;background:#fff;text-align:left;color:var(--muted);font:600 11px ui-monospace,SFMono-Regular,monospace;letter-spacing:.06em;text-transform:uppercase;padding:10px 11px;border-bottom:1px solid var(--rule);z-index:2}td{padding:10px 11px;border-bottom:1px solid rgba(45,49,66,.08);vertical-align:top}tbody tr:hover{background:rgba(45,49,66,.025)}
    .num{text-align:right;font-variant-numeric:tabular-nums;white-space:nowrap}.num small{display:block;color:var(--muted);font-size:10px}.repo b{display:block;color:var(--strong);word-break:break-word}.repo small{display:block;color:var(--muted);font-size:10px;margin-top:3px}.score b{font-size:16px}.score .grade{display:inline-block;min-width:22px;text-align:center;margin-left:7px;padding:2px 5px;border-radius:50%;font-weight:700;color:#fff}.grade.A{background:var(--accent)}.grade.B{background:var(--good)}.grade.C{background:var(--warn)}.grade.D{background:var(--muted)}.tag{display:inline-block;font:600 10px ui-monospace,monospace;padding:3px 6px;border:1px solid var(--rule);border-radius:3px;color:var(--soft);white-space:nowrap}.tag.DIRECT{border-color:var(--accent);color:var(--accent);background:var(--accent-tint)}.tag.HUMAN{color:var(--link)}.tag.AGENT{color:var(--accent)}.evidence,.rec{font-size:12px;color:var(--soft);max-width:340px}
    .toolbar{display:flex;gap:10px;align-items:center;margin:16px 0}.toolbar input,.toolbar select{border:1px solid var(--rule);background:#fff;border-radius:4px;padding:8px 10px;font:inherit;color:var(--ink)}.toolbar input{min-width:320px}.small{font-size:12px;color:var(--muted)}
    @media(max-width:1000px){.wrap{padding:24px}.kpis{grid-template-columns:repeat(2,1fr)}.grid{grid-template-columns:1fr}}@media print{body{background:#fff}.wrap{max-width:none;padding:20px}.toolbar{display:none}tr:hover{background:transparent}}
    '''


def render_dashboard():
    rows = repo_rows()
    people_rows = person_rows(True)
    top = repos[:8]
    personal = sorted([r for r in repos if r["namespace_kind"] == "user"], key=lambda r: -r["total_score"])[:8]
    group = sorted([r for r in repos if r["namespace_kind"] == "group"], key=lambda r: -r["total_score"])[:8]
    html_doc = f'''<!doctype html><html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>内部 GitLab AI 优化度审计</title><style>{common_css()}</style></head>
<body><main class="wrap"><div class="eyebrow">INTERNAL AUDIT · REVISED · 2026-10-16</div><h1>内部 GitLab AI 优化度审计</h1><p>范围：dev.bot 可见 {summary['all_visible_projects']} 个项目，剔除 {summary['self_projects_removed']} 个 dev.bot 自有仓库后为 {summary['visible_projects']} 个；主榜为近 30 天有剩余非自有提交的 {summary['repos']} 个仓库。m5agent/dev.bot 自有提交已全部剔除。</p>
<div class="kpis">
<div class="kpi"><b>{summary['visible_projects']}</b><span>非自有可见项目</span></div><div class="kpi"><b>{summary['repos']}</b><span>非自有活跃仓库</span></div><div class="kpi"><b>{summary['commits']}</b><span>非自有提交</span></div><div class="kpi"><b>{summary['root_agents_missing']}</b><span>根目录缺 AGENTS.md</span></div><div class="kpi"><b>{summary['agent_like_commits']}</b><span>agent-like 提交</span></div><div class="kpi"><b>{summary['no_agent_like_repos']}</b><span>无 agent-like 提交仓库</span></div>
</div><div class="grid"><section class="card"><h3>等级分布</h3>{heatmap_svg()}<p class="small">颜色深浅表示数量；珊瑚色为重点单元。完整 {summary['repos']} 仓明细见下方表格。</p></section><section class="card"><h3>AGENTS.md 与 agent-like 提交</h3><div class="bars"><div class="bar-row"><div class="bar-label"><span>根目录 AGENTS.md 缺失</span><b>{summary['root_agents_missing']}/{summary['repos']} · {100*summary['root_agents_missing']/summary['repos']:.1f}%</b></div><div class="bar-track"><i class="accent" style="width:{100*summary['root_agents_missing']/summary['repos']:.1f}%"></i></div></div><div class="bar-row"><div class="bar-label"><span>含嵌套 AGENTS.md 仍缺失</span><b>{summary['any_agents_missing']}/{summary['repos']} · {100*summary['any_agents_missing']/summary['repos']:.1f}%</b></div><div class="bar-track"><i style="width:{100*summary['any_agents_missing']/summary['repos']:.1f}%"></i></div></div><div class="bar-row"><div class="bar-label"><span>agent-like 提交占比</span><b>{summary['agent_like_commits']}/{summary['commits']} · {100*summary['agent_like_commits']/summary['commits']:.1f}%</b></div><div class="bar-track"><i style="width:{100*summary['agent_like_commits']/summary['commits']:.1f}%"></i></div></div></div><p class="small">直接命中来源为提交人或显式 AI 关键词；结构化说明只作为补充识别。</p></section></div>
<div class="rule"></div><h2>仓库分数概览</h2><div class="grid"><section class="card"><h3>综合 Top 8</h3><div class="bars">{bar_rows(top)}</div></section><section class="card"><h3>个人仓库 Top 8</h3><div class="bars">{bar_rows(personal)}</div></section></div><div class="grid"><section class="card"><h3>组仓库 Top 8</h3><div class="bars">{bar_rows(group)}</div></section><section class="card"><h3>解释口径</h3><p>直接证据包括仓库自身 agent 配置、agent 作者/分支、AI commit/MR 文本和明确 AI 工作流；agent-like 补充分类只看提交人或显式关键词，以及结构化详细说明。工程分来自 CI、测试、格式化、文档、依赖锁定和抽样 diff。未观察到证据不等于未使用 AI。</p><div class="legend"><span><i class="dot"></i>直接证据</span><span><i class="dot" style="background:#3b7a57"></i>agent-like 补充分类</span><span><i class="dot" style="background:#a36b17"></i>工程 30 分</span></div></section></div>
<h2>完整仓库明细</h2><div class="toolbar"><input id="search" type="search" placeholder="搜索仓库、证据或建议"><select id="kind"><option value="">全部命名空间</option><option value="user">个人</option><option value="group">组</option></select><span class="small" id="count"></span></div><div style="overflow:auto"><table id="repo-table"><thead><tr><th>#</th><th>仓库</th><th>类型</th><th>AI 分</th><th>工程分</th><th>改动质量</th><th>总分</th><th>证据 / 趋势</th><th>证据信号</th><th>建议</th></tr></thead><tbody>{rows}</tbody></table></div>
<h2>人员协作视图</h2><p>自有提交已剔除；只展示 30 天内非合并提交不少于 3 次的实名人员。人员分是协作成熟度，不是绩效分。</p><div style="overflow:auto"><table><thead><tr><th>类型</th><th>人员</th><th>非合并提交</th><th>活跃仓库</th><th>AI 消息提交</th><th>AI 分支仓库</th><th>成熟度</th><th>级别</th><th>建议</th></tr></thead><tbody>{people_rows}</tbody></table></div>
<h2>未覆盖项</h2><p>未逐仓构建、烧录、运行验证；未根据代码风格推断作者；未修改被审计仓库。CSV 包含所有字段和置信度，HTML 表格为完整明细。</p></main>
<script>const rows=[...document.querySelectorAll('#repo-table tbody tr')];const q=document.getElementById('search'),k=document.getElementById('kind'),c=document.getElementById('count');function f(){{const s=q.value.toLowerCase(),kk=k.value;let n=0;rows.forEach(r=>{{const ok=(!s||r.dataset.search.includes(s))&&(!kk||r.dataset.kind===kk);r.style.display=ok?'':'none';if(ok)n++;}});c.textContent=`显示 ${{n}} / ${{rows.length}} 个仓库`;}}q.addEventListener('input',f);k.addEventListener('change',f);f();</script></body></html>'''
    (OUT / "ai-adoption-repo-dashboard.html").write_text(html_doc, encoding="utf-8")


def render_overview():
    top = repos[:10]
    risks = sorted(repos, key=lambda r: (-r["median_commit_lines"], r["project_path"]))[:10]
    humans = [p for p in people if p["person_type"] == "human"][:12]
    rows = "".join(
        f'<tr><td class="repo"><b>{e(r["project_path"])}</b><small>{e(r["namespace_kind"]=="user" and "个人" or "组")}</small></td>'
        f'<td class="num">{r["direct_ai_score"]}</td><td class="num">{r["score_engineering"]}</td><td class="num">{r["score_change_quality"]}</td><td class="score"><b>{r["total_score"]}</b><span class="grade {r["grade"]}">{r["grade"]}</span></td><td>{EV_LABEL[r["evidence_level"]]}</td></tr>'
        for r in repos
    )
    html_doc = f'''<!doctype html><html lang="zh-CN"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>AI 优化度总览</title><style>{common_css()}
    .overview{{display:grid;grid-template-columns:1.1fr .9fr;gap:24px}}.wide{{grid-column:1/-1}}.mini{{display:grid;grid-template-columns:repeat(2,1fr);gap:12px}}.mini table{{font-size:12px}}.mini td,.mini th{{padding:7px 8px}}.overview .bars{{gap:9px}}
    </style></head><body><main class="wrap"><div class="eyebrow">INTERNAL AUDIT · AI ADOPTION SCORECARD</div><h1>内部 GitLab AI 优化度审计</h1><p>非自有可见项目 {summary['visible_projects']} 个 · 非自有活跃仓库 {summary['repos']} 个 · 非自有提交 {summary['commits']} 次 · 根目录缺 AGENTS.md {summary['root_agents_missing']}/{summary['repos']} · agent-like 提交 {summary['agent_like_commits']}/{summary['commits']} · A/B/C/D = {summary['grades']['A']}/{summary['grades']['B']}/{summary['grades']['C']}/{summary['grades']['D']}</p>
    <div class="overview"><section class="card"><h3>等级分布</h3>{heatmap_svg()}</section><section class="card"><h3>统计口径</h3><div class="mini"><div class="kpi"><b>{summary['personal']}</b><span>个人仓库</span></div><div class="kpi"><b>{summary['group']}</b><span>组仓库</span></div><div class="kpi"><b>{summary['root_agents_missing']}</b><span>缺根 AGENTS.md</span></div><div class="kpi"><b>{summary['agent_like_commits']}</b><span>agent-like 提交</span></div></div></section>
    <section class="card"><h3>综合 Top 10</h3><div class="bars">{bar_rows(top,10)}</div></section><section class="card"><h3>大提交/生成物风险 Top 10</h3><div class="bars">{''.join(f'<div class="bar-row"><div class="bar-label"><span>{e(r["project_path"])}</span><b>{r["median_commit_lines"]}</b></div><div class="bar-track"><i style="width:{min(100,max(2,r["median_commit_lines"]/max(1,risks[0]["median_commit_lines"])*100)):.1f}%"></i></div></div>' for r in risks)}</div></section>
    <section class="card wide"><h3>实名人员协作成熟度 Top 12</h3><table><thead><tr><th>人员</th><th>非合并提交</th><th>活跃仓库</th><th>AI 消息</th><th>AI 分支</th><th>成熟度</th><th>级别</th></tr></thead><tbody>{''.join(f'<tr><td><b>{e(p["display_name"])}</b></td><td class="num">{p["nonmerge_commits_30d"]}</td><td class="num">{p["active_repos_30d"]}</td><td class="num">{p["ai_message_commits_30d"]}</td><td class="num">{p["ai_branch_repos_30d"]}</td><td class="num"><b>{p["ai_collaboration_score"]}</b></td><td>{p["grade"]}</td></tr>' for p in humans)}</tbody></table></section>
    <section class="card wide"><h3>完整仓库评分卡</h3><div style="overflow:auto"><table><thead><tr><th>仓库</th><th>AI/70</th><th>工程/20</th><th>改动/10</th><th>总分</th><th>证据</th></tr></thead><tbody>{rows}</tbody></table></div><p class="small">完整证据、趋势和建议见 HTML 看板与 CSV。PNG 是静态快照，不包含悬停和筛选状态。</p></section></div></main></body></html>'''
    (WORK / "overview.html").write_text(html_doc, encoding="utf-8")


if __name__ == "__main__":
    render_dashboard()
    render_overview()
    render_report()
    print(json.dumps(summary, ensure_ascii=False, indent=2))
