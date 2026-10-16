# 内部 GitLab AI 优化度审计报告（修订版）

- 审计日期：`2026-10-16`
- 审计范围：dev.bot 可见 1004 个项目；剔除 2 个 dev.bot 自有仓库后为 1002 个。
- 主榜：近 30 天在非自有仓库中有剩余非自有提交的 76 个仓库，其中个人 38 个、组 38 个。
- 数据规模：718 次非自有提交；另有 130 次自有提交已从统计中剔除。
- 时间窗：30 天主榜 `2026-09-16` 至 `2026-10-16`；90 天趋势 `2026-07-16` 起。

## 执行摘要

修订版已排除 m5agent/dev.bot 自有仓库和自有提交，并按提交人、显式 AI 关键词和结构化详细说明重新分类 agent-like 提交。仓库综合分仍按 AI 证据 70 分、工程优化 30 分计算，结果分布为 A/B/C/D = 5/12/48/11。
AGENTS.md 在活跃仓库中的初始化率很低：根目录缺失 72/76（94.7%）；若嵌套目录也算，缺失 70/76（92.1%）。
agent-like 提交为 43/718（6.0%）；其中提交人或显式 AI 关键词直接命中的为 15 次（2.1%），仅通过结构化详细说明识别的新增 28 次（3.9%）。
仓库覆盖方面，64/76（84.2%）未观察到 agent-like 提交；严格只按作者或显式 AI 关键词，73/76（96.1%）没有直接证据。

### 重点结论

- 自有仓库和自有提交不计入主榜；原先 `agent-work-logs`、`build-esp-docker` 等自有仓库及 m5agent 提交已移除。
- 当前 agent-like 提交远低于把自有提交计入时的水平，说明此前的高占比主要来自 m5agent 自身活动。
- 结构化说明识别是启发式补充，不是 AI 作者证明；报告同时保留直接证据和非直接结构信号的边界。
- AGENTS.md 缺失仍是最大基础设施缺口，尤其是个人仓库；许多仓库即使有详细提交，也没有把 agent 约定固化到仓库中。

![AI 优化度总览](ai-adoption-overview.png)

## 方法与评分

| 维度 | 分值 | 规则 |
|---|---:|---|
| Agent 适配度 | 20 | 根级或递归 AGENTS.md、CLAUDE.md、GEMINI.md、copilot/cursor/windsurf/aider 配置、MCP/Codex/.agents 技能配置 |
| Agent 执行证据 | 30 | agent/bot 作者、窗口内 AI 分支、AI commit/trailer、合并提交中的 Codex/Claude/Cursor 证据 |
| AI 工作流与自动化 | 20 | AI 专用 workflow、agent/prompt 角色文件、AI 知识库/技能产物、MR 中的明确 AI 说明 |
| 工程优化 | 20 | CI、格式化、lint/typecheck、测试、文档、依赖锁定或版本固定 |
| 改动质量 | 10 | 约定式提交、提交粒度、抽样 diff 中测试/文档同步、生成物/二进制/回滚风险 |

agent-like 提交补充分类：直接命中提交人或显式 AI 关键词；结构化命中要求至少 4 个非空行、至少 160 字符，并包含列表、结构化标题字段或测试/验证/构建等关键词。结构化识别只作为补充信号，不自动抬高综合分。

## AGENTS.md 与 agent-like 提交

- 全部可见项目剔除自有仓库后：12/1002 根目录有 AGENTS.md，缺失 990/1002（98.8%）。
- 非自有活跃仓库：根目录有 AGENTS.md 4 个，缺失 72 个（94.7%）。
- 含嵌套目录：有 AGENTS.md 6 个，缺失 70 个（92.1%）。
- agent-like 提交：43/718（6.0%）。
- 没有 agent-like 提交的仓库：64/76（84.2%）。

## 仓库结果

### 综合 Top 12

| # | 仓库 | 总分 | 级别 | 证据 | AI 分 | 工程分 | 趋势 |
|---|---|---|---|---|---|---|---|
| 1 | m5stack-uiflow-2.0-project-group/uiflow_micropython | 43 | A | 直接证据 | 20/70 | 16/20 | 降温 |
| 2 | m5-userdemo/cardputerzero-launcher | 41 | A | 直接证据 | 17/70 | 16/20 | 降温 |
| 3 | Forairaaaaa/c160-chain-captain-userdemo | 40 | A | 直接证据 | 22/70 | 12/20 | 降温 |
| 4 | wuzhou/pms | 37 | A | 直接证据 | 17/70 | 14/20 | 降温 |
| 5 | exhibition-project/RTE2026-StickS3-Demo | 37 | A | 直接证据 | 20/70 | 14/20 | 新增/持平 |
| 6 | YuanZhiHong/stackchan-server | 31 | B | 直接证据 | 12/70 | 10/20 | 稳定 |
| 7 | m5-userdemo/M5Chain-DualKey-UserDemo | 29 | B | 直接证据 | 8/70 | 16/20 | 新增/持平 |
| 8 | LuoHaiYang/m5chain_dualkey | 26 | B | 直接证据 | 8/70 | 12/20 | 新增/持平 |
| 9 | m5-userdemo/M5Tab5X-UserDemo | 24 | B | 间接信号 | 0/70 | 20/20 | 稳定 |
| 10 | m5-userdemo/M5Unit-DoF-UserDemo | 23 | B | 间接信号 | 0/70 | 16/20 | 新增/持平 |
| 11 | jiangyeying/stackchan-v1.1-producttest | 23 | B | 直接证据 | 6/70 | 12/20 | 新增/持平 |
| 12 | m5-userdemo/M5Chain-Captain-UserDemo | 23 | B | 间接信号 | 0/70 | 18/20 | 加速 |

### 个人仓库 Top 8

| 仓库 | 总分 | 级别 | 直接 AI 分 | 证据 |
|---|---|---|---|---|
| Forairaaaaa/c160-chain-captain-userdemo | 40 | A | 22/70 | agent_instructions · ai_branch_names · ai_merge_request_text |
| wuzhou/pms | 37 | A | 17/70 | agent_instructions · ai_commit_messages · ai_artifacts_or_knowledge_paths |
| YuanZhiHong/stackchan-server | 31 | B | 12/70 | agent_tool_config · ai_artifacts_or_knowledge_paths |
| LuoHaiYang/m5chain_dualkey | 26 | B | 8/70 | agent_instructions |
| jiangyeying/stackchan-v1.1-producttest | 23 | B | 6/70 | agent_tool_config |
| luoweiyuan/p424-unit-uwb-pro | 21 | B | 0/70 | — |
| luoweiyuan/p175-tab5 | 21 | B | 5/70 | ai_branch_names |
| LuoHaiYang/stopwatchtestdemo | 20 | B | 0/70 | — |

### 组仓库 Top 8

| 仓库 | 总分 | 级别 | 直接 AI 分 | 证据 |
|---|---|---|---|---|
| m5stack-uiflow-2.0-project-group/uiflow_micropython | 43 | A | 20/70 | agent_instructions · agent_roles_or_prompts · ai_commit_messages · ai_merge_request_text |
| m5-userdemo/cardputerzero-launcher | 41 | A | 17/70 | agent_instructions · ai_commit_messages |
| exhibition-project/RTE2026-StickS3-Demo | 37 | A | 20/70 | agent_instructions · agent_tool_config · ai_artifacts_or_knowledge_paths |
| m5-userdemo/M5Chain-DualKey-UserDemo | 29 | B | 8/70 | agent_instructions |
| m5-userdemo/M5Tab5X-UserDemo | 24 | B | 0/70 | — |
| m5-userdemo/M5Unit-DoF-UserDemo | 23 | B | 0/70 | — |
| m5-userdemo/M5Chain-Captain-UserDemo | 23 | B | 0/70 | — |
| m5-userdemo/M5Chain-To-EzData-UserDemo | 20 | B | 0/70 | — |

### 需要关注的大提交/生成物风险

| 仓库 | 30 天提交 | 中位改动行 | 最大改动行 | 样本 | 建议 |
|---|---|---|---|---|---|
| jiangyeying/unit-heart2-internal-fw | 1 | 711834 | 711834 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| jiangyeying/stamp-heart-producttest | 1 | 493211 | 493211 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| m5-develop-test/P374-Unit-LCD-Plus | 1 | 387871 | 387871 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| chenrunbin/unit-uwb2-lite | 2 | 242245 | 268921 | 2 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| Renletao/chain | 1 | 119066 | 119066 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| jiangyeying/unit-heart2-esp32-test | 1 | 95750 | 95750 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| jun/p254-module-gnss-v1b | 1 | 95707 | 95707 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| jiangyeying/stackchan-v1.1-producttest | 1 | 70240 | 70240 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| factory-test-firmware-code/K162-ToughC5-FactoryTest | 3 | 56745 | 220187 | 3 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |
| m5-userdemo/M5Chain-Captain-UserDemo | 1 | 55873 | 55873 | 1 | 提交体积异常大；先拆分大改动，排除 build、二进制、生成物和 vendored 内容，再评估 AI 使用证据。 |

## 实名人员榜

自有提交已剔除；只统计 30 天内非合并提交不少于 3 次的实名人员。人员分是协作成熟度，不是绩效分。

| 姓名 | 非合并提交 | 活跃仓库 | AI 消息提交 | AI 分支仓库 | 分数 | 级别 |
|---|---|---|---|---|---|---|
| skiyubon | 17 | 1 | 4 | 0 | 49 | A |
| luoweiyuan | 139 | 9 | 1 | 1 | 42 | A |
| hlym123 | 65 | 4 | 0 | 1 | 41 | A |
| Forairaaaaa | 51 | 4 | 0 | 1 | 40 | A |
| tinyu | 10 | 1 | 0 | 0 | 32 | B |
| 袁智鸿 | 23 | 2 | 0 | 0 | 30 | B |
| dianjixz | 24 | 2 | 0 | 0 | 27 | B |
| lujiayi | 34 | 1 | 0 | 0 | 25 | B |
| weihli | 15 | 1 | 0 | 0 | 25 | B |
| XiongYang | 9 | 1 | 0 | 0 | 19 | C |
| Dylan Luo | 54 | 12 | 0 | 0 | 17 | C |
| WeiChangYuan | 10 | 5 | 0 | 0 | 16 | C |
| yaozhenquan | 18 | 6 | 0 | 0 | 15 | C |
| sean | 10 | 2 | 0 | 0 | 15 | C |
| renletao | 26 | 3 | 0 | 0 | 13 | C |
| jyy | 17 | 13 | 0 | 0 | 13 | C |
| XI LUO | 139 | 8 | 0 | 0 | 12 | C |
| Junhuang | 14 | 12 | 0 | 0 | 10 | D |

### Agent/机器人账号

本轮已按要求剔除 m5agent/dev.bot 自有提交，因此不再列入人员对比。

## 团队建议

1. **先把 AGENTS.md 作为仓库级基础项。** 个人仓库和开发仓优先在根目录初始化；复杂仓库再增加模块级 AGENTS.md。
2. **区分直接 AI 证据和结构化疑似提交。** 不要用详细说明单独证明 AI 作者身份，但可以把它作为流程改进观察项。
3. **人员层面采用试点而不是考核。** 对没有直接 agent 证据的活跃仓库，先试点 agent 分支、显式 trailer、结构化验证说明。
4. **继续治理大提交和生成物。** 排除 vendored/build 内容，拆分大改动，让 agent-like 证据和人工审查都更可信。
5. **建立月度追踪。** 复用 CSV 字段，按月比较非自有 AGENTS.md 初始化率、agent-like 提交占比和工程质量。

## 未覆盖项与解释边界

- 没有逐仓构建、烧录、硬件验证或运行测试；“代码是否由 AI 生成”不能仅凭提交说明或代码风格推断。
- 主干统计只覆盖默认分支提交；未合并分支只用于分支名和工具使用证据。
- 自有仓库和自有提交已剔除；人员身份按显示名归并，同名可能被合并。
- 结构化识别是启发式，不等于证明 AI 作者；CSV 同时保留直接证据和结构化补充字段。
- 审计为只读；没有修改、评论、合并、打标签或推送任何被审计仓库。

## 文件索引

- [交互式 HTML 看板](ai-adoption-repo-dashboard.html)
- [总览 PNG](ai-adoption-overview.png)
- [仓库指标 CSV](repo-ai-metrics.csv)
- [人员指标 CSV](people-ai-metrics.csv)
