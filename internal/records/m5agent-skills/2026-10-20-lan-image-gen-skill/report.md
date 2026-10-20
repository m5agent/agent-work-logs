# 内网文生图 Skill 配置报告

## 背景

- 来源：用户提供内网文生图端点与模型，要求配置文生图 skill。
- 端点：`http://192.168.20.38:8080/v1`，协议 `POST /v1/images/generations`（OpenAI Images）。
- 模型：主 `gpt-image-2.5-flare`，备用 `gpt-image-2.5-sunburst`。
- 约束：API key 为局域网共享密钥，仅限受控内网使用，**不得写入仓库/记录/文档/长期记忆**。

## 结论

- 状态：`PASS`
- 新建全局技能 `~/.codex/skills/lan-image-gen/`（`SKILL.md` + `scripts/generate_image.py`）。
- 密钥仅存放于 `~/.config/m5agent/lan-image-gen.json`（mode 600），脚本从该文件读取，不落任何仓库。
- 主模型与自动回退均已实测通过；脚本强制绕过代理访问内网端点。
- 内置 `imagegen` 技能未改动（其规则禁止修改自带脚本，且 CLI 路径依赖 `OPENAI_API_KEY`，不适用于本端点）。

## 证据

### 端点

```text
GET /v1/models (no auth)      -> HTTP 401 API_KEY_REQUIRED
GET /v1/models (Bearer)       -> HTTP 200, models: gpt-image-2.5-flare, gpt-image-2.5-sunburst
```

### 生成与回退

| 场景 | 结果 |
| --- | --- |
| 主模型生成 | HTTP 200，约 16.1 s，`b64_json`，产物约 993 KB |
| 强制主模型失败（不存在的模型名） | HTTP 404 `model_not_found` → 自动回退 |
| 回退模型生成 | HTTP 200，约 25.6 s，`gpt-image-2.5-sunburst`，产物约 1.06 MB，`fallback_used=true` |

### 尺寸行为

`size` 仅作提示，服务端不稳定按请求返回：

| 请求 | 实测返回 |
| --- | --- |
| 1024x1024 | 1254x1254 / 1536x1024 / 1448x1086（多次不一致） |
| 1024x1536 | 1024x1536 |
| 1536x1024 | 2172x724 |

脚本在 JSON 摘要中输出**实际返回尺寸**；需要精确尺寸时应本地裁剪/缩放。

### 安全

- 配置权限：`-rw-------`（600）。
- 技能目录内 `sk-` 密钥模式扫描：**0 命中**。
- 本记录与仓库均不含密钥。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 技能文件生成、脚本可执行 |
| transport | `PASS` | 鉴权后的 `/v1/models` 与 `/v1/images/generations` 均 200 |
| device_response | `NOT RUN` | 不涉及硬件 |
| data_behavior | `PASS` | 返回 `b64_json` 可解码为有效 PNG；主/备模型均出图 |
| visual_or_physical | `PASS`（基础） | 生成图片可正常打开（尺寸见上） |
| review | `PASS` | 先探测模型与响应格式，再实现脚本；内置技能未改动 |
| delivery | `PASS` | 技能已安装；本条记录已提交并推送 |

## 验证边界

1. **未重启验证加载**：Codex 需重启才会把新技能注入会话。
2. **未测多图**：`--n > 1` 的命名与返回未实测。
3. **未测透明背景/其他输出格式**：`--background`、`--output-format` 未验证。
4. **尺寸不保证**：服务端会重映射；精确尺寸需本地后处理。
5. **回退只验证一次**：未测试超时、连续失败等更多重试场景。

## 风险与回滚

- 不可逆操作：无。
- 影响面：新增一个全局技能与其本地配置；不影响内置 `imagegen`。
- 回滚：删除 `~/.codex/skills/lan-image-gen` 与 `~/.config/m5agent/lan-image-gen.json`。
- 数据边界：密钥不在记录中；记录仅含端点、模型名与验证结果。
