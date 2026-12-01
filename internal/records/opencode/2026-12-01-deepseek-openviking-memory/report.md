# 本机 opencode：DSH 同款 DeepSeek 模型 + OpenViking 每会话记忆

## 1. 背景与目标

用户要求：在这台 Mac 上安装 opencode，默认模型使用 DSH 正在用的 DeepSeek 模型，
并接上 OpenViking 记忆库，保证**每个** opencode 会话都有记忆。

拆成三个可验收目标：

1. `opencode` 可用，且不指定参数时默认走 DeepSeek 官方模型。
2. 每个会话开始即自动召回相关记忆（读）。
3. 每个会话结束后记忆可被抽取入库（写），无需人工操作。

## 2. 环境

| 项 | 值 |
| --- | --- |
| 主机 | macOS 26.5.1 (25F80), arm64 |
| opencode | v2.4.3，Homebrew `anomalyco/tap/opencode-v2`，二进制 `/opt/homebrew/bin/opencode` |
| Node | v26.13.1（仅用于工具链，opencode 为自包含二进制） |
| OpenViking | 0.5.3，本地 uv tool 安装，服务 `127.0.0.1:1933` |
| 记忆后端 | `viking://user/m5agent`（account `default`） |

## 3. 实现

### 3.1 模型（`~/.config/opencode/opencode.jsonc`）

自定义 provider `deepseek-official`，包 `@opencode/ai/providers/openai-compatible`，
`baseURL=https://api.deepseek.com/v1`，模型 `deepseek-flash` 与 `deepseek-v4-pro`。
默认模型与 `small_model` 均为 `deepseek-official/deepseek-flash`。

- 凭据来自 DSH 的 `DEEPSEEK_API_KEY`，写入 `~/.config/opencode/secrets/deepseek.key`（600），
  配置文件用 `{file:./secrets/deepseek.key}` 引用，不把密钥写进配置正文。
- 模型能力按服务端 `/v1/models` 的真实值填写：`limit.context=1048576`、
  `limit.output=393216`、`capabilities.input=[text,image]`、`capabilities.tools=true`、
  `reasoning.effort=[low,high]`。

### 3.2 召回（读）

`~/.config/opencode/plugins/openviking-memory/index.ts`，opencode v2 插件：

- 注册 `ctx.session.hook("context")`，在每次模型调用前取最后一条用户输入作为 query，
  调用 OpenViking `POST /api/v1/search/search`（`mode=context, purpose=coding`，
  与 Codex/DSH 记忆插件同一接口与同一注入模板）。
- 注入为 `event.system.push({type:"text", text:"<openviking-context>…"})`；
  按 `sessionID + query` 缓存 10 分钟，避免每一步都检索；同一会话并发只发一次请求。
- 失败即静默返回空块（8 秒超时），OpenViking 不可用不影响对话。

MCP：`mcp.servers.openviking` 指向 `http://127.0.0.1:1933/mcp`，
`Authorization: Bearer {file:./secrets/openviking.key}`，连接后暴露 24 个工具
（find/search/read/remember 等），模型可主动补充检索或写入。

### 3.3 写入（捕获）

opencode v2 的会话库结构与 OpenViking 0.5.3 自带的 opencode 适配器（针对 1.x 的
`session/message/part`）不一致，实际为 `session_v2/session_message/session_part`。
取「就地补齐适配器 + 常驻 ingest」方案，避免另建影子库或自研捕获链路：

1. `patches/0001-opencode-v2-adapter.patch`：`opencode.py` 同时支持 v1/v2 两种表结构。
   v2 中用户文本在 `session_message.data.text`，助手文本在 `session_part(type='text')`，
   按 `ordinal` 排序；消息完成判定沿用 `time.completed` / `finish`。
2. `patches/0002-poller-idle-commit.patch`：修复 watch 模式下空闲提交不触发的问题。
   原实现在每个轮询 tick 都把 `last_activity` 重置为当前时间，而 tick 后立刻检查空闲，
   于是短会话永远等不到空闲窗口，只能在进程退出时被 `_flush_all` 提交。
   补丁改为「只有真正追加新消息才刷新空闲计时」。
3. `~/.openviking/ov.conf` 增加 `ingest` 段：`enabled=true`、`harnesses.opencode.mode=watch`、
   `poll_interval_seconds=8`、`commit_idle_seconds` 默认 5 秒。
4. launchd `ai.openviking.ingest.opencode` 常驻运行
   `openviking-server ingest watch --harness opencode`，KeepAlive + RunAtLoad。

补丁以脚本固化：`~/.config/opencode/openviking-bridge/reapply.sh` 幂等重放，
锚点文本变化时**报错退出**而不是静默跳过；`check.sh` 校验两处补丁是否仍在位。

### 3.4 全局指引

`~/.config/opencode/AGENTS.md` 说明：记忆已自动注入、如何用 OpenViking 工具按需检索与写入、
写记忆的粒度要求、以及不得写入密钥/内网地址。

## 4. 执行与验证

| # | 动作 | 结果 |
| --- | --- | --- |
| 1 | `brew install anomalyco/tap/opencode-v2` | `opencode v2.4.3` |
| 2 | `opencode models` | 出现 `deepseek-official/deepseek-flash`、`deepseek-official/deepseek-v4-pro` |
| 3 | `opencode run --standalone "只回复：OK"` | 正常返回，provider/model 正确 |
| 4 | 新会话问「系统提示里有没有 `<openviking-context>`」 | 模型回答「有」，并复述首条记忆 uri 与内容 → 召回注入成立 |
| 5 | 用真实历史提问（DeskFolio 3.2.6 审查结论） | 返回完整理由与来源 uri → 召回质量成立 |
| 6 | `ingest backfill --dry-run` → 实际 backfill | 2 会话 / 4 消息 / 2 次提交 |
| 7 | 新会话 + 等待 | 25 秒内 `commit_count=1`、`pending_tokens=0`（修复前必须重启进程才提交） |
| 8 | 全量核对 | opencode `session_v2` 8 行 = ingest cursor 8 行，8/8 提交完成 |
| 9 | 记忆产出核对 | 会话抽取出的记忆文件已生成，内容无密钥、无内网地址 |
| 10 | `check.sh --deep` | 全部检查通过 |

## 5. 边界与风险

- 本轮只做本机 CLI 验证；opencode TUI 的长时间交互、Desktop/Web 客户端未验证（NOT RUN）。
- 插件仅注入「相关记忆」，不保证每次都有命中；无命中时不注入任何内容，这是预期行为。
- ingest 走本机 OpenViking 服务；若 1933 服务停止，捕获会失败（watch 进程保留游标，
  恢复后继续），召回插件则静默降级。
- 两处补丁位于 OpenViking 的 site-packages：执行 `uv tool upgrade openviking` 后会被覆盖，
  需要 `reapply.sh` 重放，否则 v2 会话无法入库（适配器会以「no such table: session」报错，
  失败是可见的，不会静默丢数据）。
- 记忆抽取由 OpenViking 的模型判断是否有价值，短会话可能抽出 0 条记忆，属正常。

## 6. 回滚

1. 停用捕获服务：`launchctl bootout gui/$(id -u)/ai.openviking.ingest.opencode`，
   删除 `~/Library/LaunchAgents/ai.openviking.ingest.opencode.plist`。
2. 还原 OpenViking 补丁：把 `opencode.py`、`poller.py` 的 `.bak-*` 备份覆盖回去。
3. 移除 opencode 配置：`~/.config/opencode/opencode.jsonc`、`AGENTS.md`、
   `plugins/openviking-memory/`、`secrets/`、`openviking-bridge/`。
4. 卸载 opencode：`brew uninstall opencode-v2`。
5. 以上任一操作都不影响 OpenViking 服务本身与其他 harness 的记忆链路。
