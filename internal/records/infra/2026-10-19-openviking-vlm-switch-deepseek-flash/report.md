# OpenViking VLM 切换为 Codex 同款 deepseek-flash：变更与重启报告

## 背景

- 来源：用户要求把 OpenViking 当前 VLM（`doubao-seed-evolving`）改为 Codex 正在使用的 `deepseek-flash`，
  并明确 **API key 与 URL 与 Codex 共用**、**embedding 不动**，随后重启服务。
- 变更前：`volcengine / doubao-seed-evolving / ark.cn-beijing.volces.com`。
- Codex 侧：`model=deepseek-flash`，`model_providers.custom.base_url=https://api.codex.m5stack.com/v1`，`wire_api=responses`。

## 结论

- 状态：`PASS`
- VLM 已切换为 **`openai-codex/deepseek-flash`**，`api_base` 与 `api_key` 均取自 Codex 配置。
- 选择 `openai-codex` provider 的依据：OpenViking 源码中该 provider 对应 `CodexVLM` 后端，内部走 **Responses API**，
  与 Codex 的 `wire_api="responses"` 一致；且支持显式 `api_key`/`api_base` 覆盖，无需 Codex OAuth。
- Embedding 未改动，仍为 `doubao-embedding-vision-251215`（dimension 1024，doctor 实测 probe ok）。
- 服务已重启并通过健康检查与**真实多模态调用**验证。

## 证据

### 变更内容

```text
vlm.provider  : volcengine      -> openai-codex
vlm.model     : doubao-seed-evolving -> deepseek-flash
vlm.api_base  : ark.../api/v3   -> https://api.codex.m5stack.com/v1
vlm.api_key   : <共用 Codex 的 experimental_bearer_token，未记录>
embedding     : 未改动（volcengine/doubao-embedding-vision-251215, dim 1024）
```

配置备份：`~/.openviking/ov.conf.bak-20261019-165016`（mode 600）。

### 重启排障（真实障碍）

1. `launchctl kickstart -k gui/<uid>/ai.openviking.server` 返回 0，但服务未恢复。
2. `launchctl print` 显示 `last exit code = 1`、`runs = 11`（崩溃循环）。
3. `server.log` 明确报错：`vikingbot gateway port 18790 is already in use.`
4. 定位到遗留进程：`vikingbot gateway --port 18790 --config ~/.openviking/ov.conf`，**PPID=1**（已脱离父进程，运行 15 天）。
5. 清理该进程后再次 kickstart，5 次健康探测后恢复。
6. 重启后：服务 PID 28791（1933）、网关 PID 28798（18790）。

### 验证

| 项 | 结果 |
| --- | --- |
| `openviking-server doctor` | `Config PASS`；`Embedding PASS ... probe ok`；`VLM PASS openai-codex/deepseek-flash (explicit api_key)`；`All checks passed` |
| `/health` | `healthy=true`、`version 0.4.23` |
| `/ready` | `ready`（agfs / vectordb / api_key_manager / embedding 均 ok） |
| 真实多模态调用 | 发送 96×96 红色方块图片并询问颜色 → 返回 **「红色」**；调用回显 `provider=openai-codex, model=deepseek-flash` |

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 配置 JSON 合法、doctor Config PASS |
| transport | `PASS` | 服务 1933 与网关 18790 均重新监听，健康检查通过 |
| device_response | `PASS` | OpenViking 自身配置栈完成一次真实 VLM 调用并返回正确结果 |
| data_behavior | `PASS` | 返回内容与图片事实一致（红色方块 → 「红色」）；embedding 维度仍为 1024 |
| visual_or_physical | `NOT RUN` | 不涉及硬件 |
| review | `PASS` | 先核对 Codex 配置与 OpenViking provider 源码再改；未直接猜测 provider 名 |
| delivery | `PASS` | 服务已恢复；本条记录已提交并推送内部 GitLab |

## 验证边界

1. **只测一张静态图片**：未覆盖复杂版面、长图、多图、音视频。
2. **未做成本/延迟对比**：未量化与 doubao-seed-evolving 的差异。
3. **未重新索引**：embedding 未变，故无需重建；本次也未触发重建。
4. **单机单服务**：未验证其他节点。
5. **密钥未落档**：配置含共用 API key，本记录不保存该值。
6. **VikingBot 网关遗留进程问题**：本次手动清理，未改 LaunchAgent 的停止逻辑；后续重启仍可能复现。

## 风险与回滚

- 不可逆操作：无（配置已备份）。
- 影响面：OpenViking 的图片/多模态理解改走 Codex 同款 DeepSeek 通道；embedding 与检索行为不变。
- 回滚：恢复 `~/.openviking/ov.conf.bak-20261019-165016` 后按同样流程重启即可。
- 数据边界：本记录不含内网端点之外的敏感信息与任何密钥；API 地址为 Codex 使用的服务地址。
