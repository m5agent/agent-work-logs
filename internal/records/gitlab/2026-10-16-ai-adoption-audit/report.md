# 内部 GitLab AI 优化度审计报告

- 审计日期：`2026-10-16`
- 审计范围：dev.bot 可见 1004 个 GitLab 项目；近 30 天有提交的 79 个仓库进入主榜。
- 时间窗：30 天主榜 `2026-09-16` 至 `2026-10-16`；90 天趋势 `2026-07-16` 至 `2026-10-16`。
- 数据规模：848 次 30 天提交，40 个个人仓库，39 个组仓库。
- 交付层级：内部审计；未做逐仓构建、烧录或运行验证。

## 执行摘要

本次共计算 79 个仓库的 AI 优化度，综合分为 0–100；AI 证据层占 70 分，工程优化层占 30 分。结果分布为 A/B/C/D = 3/6/38/32。
直接 AI 证据仓库 16 个，抽样审查仓库 70 个、抽样提交 166 个。人员榜中实名人类 18 人，agent/机器人账号 1 个，另列不混排。

### 关键判断

- AI 工具使用证据主要集中在少数高活跃仓库：`AGENTS.md`/`CLAUDE.md`、`.github/agents`/`.github/prompts`、`m5agent` 提交、`codex/`/`m5agent/` 分支和 AI 关键词提交消息。
- 个人仓库与组仓库的平均分接近，但个人仓库贡献了更多近期提交；差异主要来自命名空间活跃度，而不是平台类型本身。
- 多数仓库能观察到工程基础或提交活跃度，却没有直接 AI 使用证据；报告统一写成“未观察到 AI 证据”，不推断代码作者。
- 90 天趋势标签：加速 17、稳定 13、降温 11、新增/持平 38。

![AI 优化度总览](ai-adoption-overview.png)

## 方法与评分

| 维度 | 分值 | 规则 |
|---|---:|---|
| Agent 适配度 | 20 | 根级或递归 AGENTS.md、CLAUDE.md、GEMINI.md、copilot/cursor/windsurf/aider 配置、MCP/Codex/.agents 技能配置 |
| Agent 执行证据 | 30 | agent/bot 作者、窗口内 AI 分支、AI commit/trailer、合并提交中的 Codex/Claude/Cursor 证据 |
| AI 工作流与自动化 | 20 | AI 专用 workflow、agent/prompt 角色文件、AI 知识库/技能产物、MR 中的明确 AI 说明 |
| 工程优化 | 20 | CI、格式化、lint/typecheck、测试、文档、依赖锁定或版本固定 |
| 改动质量 | 10 | 约定式提交、提交粒度、抽样 diff 中测试/文档同步、生成物/二进制/回滚风险 |

证据等级：`DIRECT` 为直接证据，`INDIRECT` 只有工程或规范信号，`NONE_OBSERVED` 为本次未观察到 AI 证据。所有仓库均保留 `confidence` 和 `diff_review` 边界。

## 仓库结果

### 综合 Top 12

| # | 仓库 | 总分 | 级别 | 证据 | AI 分 | 工程分 | 趋势 |
|---|---|---|---|---|---|---|---|
| 1 | m5stack-uiflow-2.0-project-group/uiflow_micropython | 51 | A | 直接证据 | 28/70 | 16/20 | 降温 |
| 2 | imliubo-projects/esp-flasher-by-esp32p4 | 50 | A | 直接证据 | 32/70 | 12/20 | 加速 |
| 3 | dev.bot/agent-work-logs | 47 | A | 直接证据 | 32/70 | 8/20 | 新增/持平 |
| 4 | m5-userdemo/cardputerzero-launcher | 41 | B | 直接证据 | 17/70 | 16/20 | 降温 |
| 5 | Forairaaaaa/c160-chain-captain-userdemo | 40 | B | 直接证据 | 22/70 | 12/20 | 降温 |
| 6 | wuzhou/pms | 37 | B | 直接证据 | 17/70 | 14/20 | 降温 |
| 7 | exhibition-project/RTE2026-StickS3-Demo | 37 | B | 直接证据 | 20/70 | 14/20 | 新增/持平 |
| 8 | dev.bot/build-esp-docker | 33 | B | 直接证据 | 20/70 | 8/20 | 新增/持平 |
| 9 | YuanZhiHong/stackchan-server | 31 | B | 直接证据 | 12/70 | 10/20 | 稳定 |
| 10 | m5-userdemo/M5Chain-DualKey-UserDemo | 29 | C | 直接证据 | 8/70 | 16/20 | 新增/持平 |
| 11 | LuoHaiYang/m5chain_dualkey | 26 | C | 直接证据 | 8/70 | 12/20 | 新增/持平 |
| 12 | m5-userdemo/M5Tab5X-UserDemo | 24 | C | 间接信号 | 0/70 | 20/20 | 稳定 |

### 个人仓库 Top 8

| 仓库 | 总分 | 级别 | 直接 AI 分 | 证据 |
|---|---|---|---|---|
| dev.bot/agent-work-logs | 47 | A | 32/70 | agent_instructions · agent_author_commits · ai_commit_messages · ai_artifacts_or_knowledge_paths |
| Forairaaaaa/c160-chain-captain-userdemo | 40 | B | 22/70 | agent_instructions · ai_branch_names · ai_merge_request_text |
| wuzhou/pms | 37 | B | 17/70 | agent_instructions · ai_commit_messages · ai_artifacts_or_knowledge_paths |
| dev.bot/build-esp-docker | 33 | B | 20/70 | agent_instructions · agent_author_commits |
| YuanZhiHong/stackchan-server | 31 | B | 12/70 | agent_tool_config · ai_artifacts_or_knowledge_paths |
| LuoHaiYang/m5chain_dualkey | 26 | C | 8/70 | agent_instructions |
| jiangyeying/stackchan-v1.1-producttest | 23 | C | 6/70 | agent_tool_config |
| luoweiyuan/p424-unit-uwb-pro | 21 | C | 0/70 | — |

### 组仓库 Top 8

| 仓库 | 总分 | 级别 | 直接 AI 分 | 证据 |
|---|---|---|---|---|
| m5stack-uiflow-2.0-project-group/uiflow_micropython | 51 | A | 28/70 | agent_instructions · agent_roles_or_prompts · ai_branch_names · ai_commit_messages · ai_merge_request_text |
| imliubo-projects/esp-flasher-by-esp32p4 | 50 | A | 32/70 | agent_instructions · agent_roles_or_prompts · agent_author_commits · ai_artifacts_or_knowledge_paths |
| m5-userdemo/cardputerzero-launcher | 41 | B | 17/70 | agent_instructions · ai_commit_messages |
| exhibition-project/RTE2026-StickS3-Demo | 37 | B | 20/70 | agent_instructions · agent_tool_config · ai_artifacts_or_knowledge_paths |
| m5-userdemo/M5Chain-DualKey-UserDemo | 29 | C | 8/70 | agent_instructions |
| m5-userdemo/M5Tab5X-UserDemo | 24 | C | 0/70 | — |
| m5-userdemo/M5Unit-DoF-UserDemo | 23 | C | 0/70 | — |
| m5-userdemo/M5Chain-Captain-UserDemo | 23 | C | 0/70 | — |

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

只统计 30 天内非合并提交不少于 3 次的人；agent/机器人账号单列。人员分是 AI 协作成熟度，不是绩效分。

| 类型 | 姓名 | 非合并提交 | 活跃仓库 | AI 消息提交 | AI 分支仓库 | 分数 | 级别 |
|---|---|---|---|---|---|---|---|
| human | skiyubon | 17 | 1 | 4 | 0 | 49 | A |
| human | luoweiyuan | 139 | 9 | 1 | 1 | 42 | B |
| human | hlym123 | 65 | 4 | 0 | 1 | 41 | B |
| human | Forairaaaaa | 51 | 4 | 0 | 1 | 40 | B |
| human | tinyu | 10 | 1 | 0 | 0 | 32 | B |
| human | 袁智鸿 | 23 | 2 | 0 | 0 | 30 | B |
| human | dianjixz | 24 | 2 | 0 | 0 | 27 | C |
| human | lujiayi | 34 | 1 | 0 | 0 | 25 | C |
| human | weihli | 15 | 1 | 0 | 0 | 25 | C |
| human | XiongYang | 9 | 1 | 0 | 0 | 19 | C |
| human | Dylan Luo | 54 | 12 | 0 | 0 | 17 | C |
| human | WeiChangYuan | 10 | 5 | 0 | 0 | 16 | C |
| human | yaozhenquan | 18 | 6 | 0 | 0 | 15 | C |
| human | sean | 10 | 2 | 0 | 0 | 15 | C |
| human | renletao | 26 | 3 | 0 | 0 | 13 | D |
| human | jyy | 17 | 13 | 0 | 0 | 13 | D |
| human | XI LUO | 139 | 8 | 0 | 0 | 12 | D |
| human | Junhuang | 14 | 12 | 0 | 0 | 10 | D |

### Agent/机器人账号（单列）

| 账号 | 非合并提交 | 活跃仓库 | AI 消息提交 | AI 分支仓库 | 分数 | 级别 |
|---|---|---|---|---|---|---|
| m5agent | 130 | 4 | 5 | 1 | 65 | A |

## 团队建议

1. **先补可追溯的 AI 使用约定。** 高频仓库优先加入 `AGENTS.md`/`CLAUDE.md`、agent 分支命名和提交/ MR 说明，避免只有结果、没有使用路径。
2. **把 AI 适配和工程质量分开看。** CI、测试、格式化、文档和依赖锁定仍然是基础项，不能因为“有 agent”就跳过。
3. **给高活跃个人仓库做轻量治理。** 个人仓库开发速度快，但本次观察到部分超大提交、生成物或二进制进入历史；应约定变更粒度、产物目录和 review 边界。
4. **人员层面采用试点而不是考核。** 对没有直接 AI 证据但提交纪律较好的人，建议在一个仓库试点 agent 分支/ trailer；对有直接证据的人，要求把验证和未覆盖项写进提交或 MR。
5. **建立月度追踪。** 复用本次 CSV 字段，按月比较直接证据、工程优化和改动质量，不要把一次静态审计当成最终结论。

## 未覆盖项与解释边界

- 没有逐仓构建、烧录、硬件验证或运行测试；“代码是否由 AI 生成”不能仅凭代码风格推断。
- 30 天主榜只覆盖默认分支提交；未合并分支只用于分支名和工具使用证据。
- 90 天趋势以同一 79 个 30 天主榜仓库为基数；90 天新增但近 30 天无提交的仓库仅做总体范围说明。
- 人员身份按显示名归并，同名可能被合并；`people-ai-metrics.csv` 保留稳定匿名 `person_id`，不在报告中输出邮箱。
- 审计为只读；没有修改、评论、合并、打标签或推送任何被审计仓库。归档只进入内部 work-log 仓库。

## 文件索引

- [交互式 HTML 看板](ai-adoption-repo-dashboard.html)
- [总览 PNG](ai-adoption-overview.png)
- [仓库指标 CSV](repo-ai-metrics.csv)
- [人员指标 CSV](people-ai-metrics.csv)
