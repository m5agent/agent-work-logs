# OpenViking VLM 切换为 Codex 同款 deepseek-flash（并重启服务）

- 日期：`2026-10-19`
- 结果：`PASS`（配置切换、服务重启、真实多模态调用验证通过）
- 工作类型：`infra_baseline` + `service_debug`
- 问题来源：用户要求把 OpenViking 的 VLM 改成 Codex 当前使用的 `deepseek-flash`，API key 与 URL 与 Codex 共用，embedding 不动，然后重启服务
- 环境：Apple Silicon 工作站；OpenViking 0.4.23（LaunchAgent `ai.openviking.server`）

## 结论

- VLM：`volcengine/doubao-seed-evolving` → **`openai-codex/deepseek-flash`**
  - `api_base` = Codex 的 `https://api.codex.m5stack.com/v1`
  - `api_key` = 与 Codex `model_providers.custom.experimental_bearer_token` 共用（未落档）
  - 选用 `openai-codex` provider：其内部走 Responses API，与 Codex 的 `wire_api="responses"` 一致
- Embedding：**未改动**，仍为 `volcengine/doubao-embedding-vision-251215`，dimension 1024（doctor 实测 probe ok）
- 重启过程遇到一个真实障碍：`launchctl kickstart -k` 后原服务残留的 **vikingbot gateway 子进程（PID 80090，PPID=1）仍占用 18790 端口**，
  导致新服务启动时 "port 18790 is already in use" 并进入崩溃循环（exit 1）。清理该遗留进程后重启成功。

## 关键证据

- 配置校验：`openviking-server doctor` → `VLM: PASS openai-codex/deepseek-flash (explicit api_key)`；`Config: PASS`；`All checks passed`。
- 服务健康：`/health` → healthy、v0.4.23；`/ready` → ready（agfs/vectordb/api_key_manager/embedding 均 ok）。
- **真实多模态调用**：用 OpenViking 自身配置栈发送一张红色方块图片并提问颜色，返回 **「红色」**。
- 重启后进程：服务 `1933`、网关 `18790` 均为新 PID（28791 / 28798）。
- 配置备份：`~/.openviking/ov.conf.bak-20261019-165016`（mode 600）。

## 文件

- `report.md`：完整报告（变更、重启排障、验证、边界、回滚）
- `run.json`：机器可读记录
- `evidence/verification.txt`：校验与调用证据（脱敏）

## 未覆盖项

- **只验证了一张静态图片**：未覆盖复杂版面、长图、多图、音视频等场景。
- **未做成本/延迟对比**：未量化与 doubao-seed-evolving 的差异。
- **未改 embedding**：按要求保持原样，未做重新索引。
- **单机单服务**：未验证其他节点或客户端。
- **密钥未落档**：配置中包含与 Codex 共用的 API key，本记录不保存该值。
