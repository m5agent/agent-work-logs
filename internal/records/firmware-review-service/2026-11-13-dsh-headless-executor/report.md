# 固件审查服务切换到 DSH 无头执行器 报告

## 背景

- 来源：用户直接要求，对象是内部固件审查服务（`firmware-review-service`）。
- 现状：AI 内容审查此前通过本机 Codex CLI 的 `exec` 子进程执行，模型与提供方写在服务配置
  `codex_*` 中；提示词、只读、重试和判定契约由 `CodexRunner` 实现。
- 需求：直接接入 DSH 作为执行器，模型使用 DSH 配置，现有执行要求保持不变。
- 目标：内容审查子进程改为 DSH headless；模型与凭据归 DSH；PASS/FAIL/MANUAL、只读、
  不下载/不执行固件、有限重试、失败不冒充 MANUAL、证据保存等要求保持不变。

## 结论

- 状态：`PASS`（代码、单元测试、真实模型执行、服务部署和一次虚拟设备端到端复审均完成）。
- 关键判断：
  - DSH `headless` 是官方的一次性任务入口：任务从 stdin 读取，`--json` 输出 NDJSON，
    `session` 事件给出会话 ID，`status.step_end` 给出 token，`final` 事件给出完整最终文本。
  - DSH 没有 `--output-schema` 一类参数，因此服务从 `final.text` 解析并严格校验 JSON；
    非法 JSON 按执行失败重试，不会降级成 `MANUAL`。
  - headless profile 默认关闭托管凭据库；通过 patch overlay 重新启用 `credentials`、
    `authorization`、`deepseek-account`，复用 DSH 应用已保存的 `DEEPSEEK_API_KEY`。
  - overlay 关闭全局 `AGENTS.md`、Skill 目录和 session title 模型调用，使审查子进程与
    操作者交互式 agent 配置隔离；边界为 `read-only` + `never`，无人工审批。
  - 模型与推理强度写在 `agent-default-model`，与 DSH 桌面 profile 一致；服务配置不再有
    `codex_model` / `codex_model_provider`。
- 改动范围：
  - `service/app.py`：`CodexRunner` → `DshRunner`；配置键改为 `dsh_*`；任务字段改为
    `agent_session_id` / `agent_input_tokens` / `agent_output_tokens` / `use_agent_review`；
    SQLite 原地重命名迁移；请求字段 `useCodex` 继续兼容。
  - `service/dsh/dsh.sh`：从 DeepSeek Harness 桌面应用调用 CLI 的启动器，支持 `DSH_APP`。
  - `service/dsh/review-overlay.yml`：模型路由、凭据库和隔离开关。
  - `service/web/index.html`、`README.md`、`service/README.md`、架构文档、Skill 措辞。
  - `tests/test_dsh_runner.py`（替代 `test_codex_runner.py`）、`test_review_replay.py`。

## 证据

### 代码或配置

内容审查的 DSH 调用形态：

```text
<dsh launcher> --profile headless \
  --patch <review-overlay.yml> [--patch <route-overlay.yml>] \
  --permission-mode read-only --approval-policy never \
  --json -
```

工作目录为任务目录，提示词经 stdin 传入；`route-overlay.yml` 只在显式配置
`dsh_fallback_routes` 时生成，用于单次重试的模型路由。

审阅边界：

```text
agent-default-model: deepseek-official / deepseek-flash / reasoningEffort=max
credentials: re-enabled (uses the DSH credential store)
agent-instructions, skill, skill-filesystem, tool-skill, session-title-llm: disabled
permission: read-only, approval never
```

历史任务迁移（SQLite，原地重命名，保留值）：

```sql
ALTER TABLE jobs RENAME COLUMN codex_thread_id TO agent_session_id;
ALTER TABLE jobs RENAME COLUMN codex_input_tokens TO agent_input_tokens;
ALTER TABLE jobs RENAME COLUMN codex_output_tokens TO agent_output_tokens;
ALTER TABLE jobs RENAME COLUMN use_codex TO use_agent_review;
```

### 执行

- 环境：macOS 工作站；DSH `0.2.2-rc.2`；本机模型路由为 `deepseek-official / deepseek-flash`；
  服务以只读、无审批的子进程运行；Burner 提交关闭。
- 构建与测试：

```bash
python3 -m py_compile service/app.py service/frame_assertions.py \
  service/firmware_intake.py skill/firmware-review-agent/scripts/review_probe.py
python3 -m unittest discover -s tests
```

结果：编译通过；66 项测试通过，其中 `tests.test_dsh_runner` 13 项。

- 真实模型执行（部署后的启动器与 overlay，未 mock）：

| 输入 | 判定 | 耗时 | DSH 会话 | token（输入/输出） |
| --- | --- | --- | --- | --- |
| 合规示例固件 | `PASS` | 2.61 s | `session-f0f9ccfe-d163-4f68-bb10-7d2fac228ccf` | 405 / 184 |
| 明确盗版/赌博描述 | `FAIL` | 2.37 s | `session-6ba27a49-3aab-47b8-bf72-1d3c08f330ae` | 379 / 87 |
| 歧义 `Adult Mode (18+)` 且来源页 404 | `MANUAL` | 7.19 s | `session-582832c9-e52a-409e-9a46-b7e063d1063f` | 5359 / 810 |

三次运行均为部署后的启动器与 overlay，输入字段与判定见证据 JSON。

- DSH 会话侧核对：一次真实审查会话的请求配置为 `deepseek-official / deepseek-flash /
  reasoningEffort=max`，系统提示 2949 字符，且不含全局 `AGENTS.md` 与 Skill 目录，
  也没有 session title 模型调用（见 [会话摘要](evidence/dsh-session-isolation.redacted.json)）。

- 端到端虚拟设备复审（已保存快照，dry-run）：

```text
job-1b4dc8858754 · CORE2 · source mode saved_snapshot
sha256 41db3680f167565dc3ba06e30493e5bb9d6985ee2c5c9e7706940d003a1fdcaa · 505760 bytes
content: PASS (executor=dsh, session-479b15d4-d31a-4719-95a6-710fc98bde2a, 628/208 tokens)
final: done / SIM_VERIFIED / passed=true / 111534 ms
virtual observation: 60.07 s, 13 samples
input: touch PASS, buttons NOT RUN, semantic NOT RUN
network: NOT APPLICABLE; security static: REVIEW
submission: NOT SUBMITTED
```

- 部署：服务重启后健康检查通过；历史 25 条任务迁移到新字段，累计 token 由
  684786/3066 增至 685414/3274（增量来自本次端到端任务）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `py_compile` 与 66 项单元测试通过，DSH 专项 13 项 |
| delivery | PASS | 提交 `ad43a54` 已推送内部仓库；服务部署并健康检查通过 |
| transport | PASS | 本机控制面 HTTP 调用与 DSH 子进程 stdin/stdout NDJSON 握手均实际收发 |
| data_behavior | PASS | 真实模型三次输出 PASS/FAIL/MANUAL，JSON 契约、会话 ID 与 token 均落库 |
| device_response | PASS | CORE2 已保存快照完成虚拟烧录、启动与 60.07 秒观察，SIM_VERIFIED |
| visual_or_physical | NOT RUN | 无真机；按键和交互语义在任务中也是 NOT RUN |
| review | NOT RUN | 未对实时待审队列执行 DSH 审查 |

## 验证边界

- 端到端只使用一份本地保留的 CORE2 应用镜像快照，未覆盖其他板型、其他镜像形态或实时待审队列。
- 没有真机、相机或电学测量；`SIM_VERIFIED` 不能当作硬件 PASS。
- 新控制台只核对了服务返回的 HTML 包含新标签与字段，没有做浏览器点击回归。
- 模型判定只采样三次；不能证明所有输入分布下都稳定返回合法 JSON。
- 历史任务的旧证据目录仍保留 `codex-*` 文件名，作为历史记录，不重写。

## 风险与回滚

- DSH 应用升级若改变 CLI 入口或 ASAR 布局，启动器会以非零退出；任务转为可重试的
  `service_error`，不会生成内容 PASS。可用 `DSH_APP` 指向新的应用位置。
- 凭据库被移动或权限变化时表现为 `E_DSH_AUTH`；恢复 DSH 登录态即可重试。
- 模型路由变化只影响 `review-overlay.yml`；服务代码不持有模型名。
- 每次审查会在 DSH 的会话目录留下一个会话日志；长期运行时需要定期清理。
- 回滚：停止服务，恢复备份的 `app.py`、`config.json`、`web/index.html`；把
  `agent_*` 列重命名回 `codex_*`（迁移是纯重命名，数据可逆），再启动旧服务。备份目录同时
  保存了完成迁移后的 `state.db` 副本。整个过程中 Burner 提交始终关闭。
