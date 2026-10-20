# 配置内网文生图 Skill（LAN OpenAI Images 端点）

- 日期：`2026-10-20`
- 结果：`PASS`（技能与配置就绪；主模型与自动回退均实测通过）
- 工作类型：`infra_baseline`
- 问题来源：用户提供内网文生图端点与模型，要求配置文生图 skill
- 环境：Apple Silicon 工作站；Codex 全局技能目录 `~/.codex/skills`

## 结论

新建全局技能 **`lan-image-gen`**，封装内网 OpenAI Images 兼容端点：

- 端点：`http://192.168.20.38:8080/v1`（`POST /v1/images/generations`）
- 主模型：`gpt-image-2.5-flare`；备用：`gpt-image-2.5-sunburst`
- 密钥：存放于 `~/.config/m5agent/lan-image-gen.json`（**mode 600**），**未写入技能目录、本记录或任何仓库**
- 行为：主模型失败时自动回退备用模型；强制绕过代理访问内网
- 内置 `imagegen` 技能未改动（其规则禁止修改自带脚本，且其 CLI 走 `OPENAI_API_KEY`，不适用于该内网端点）

## 关键证据

- `/v1/models`（带鉴权）返回 2 个模型：`gpt-image-2.5-flare`、`gpt-image-2.5-sunburst`。
- 主模型生成：HTTP 200，约 **16 s**，返回 `b64_json`，产物约 993 KB。
- 回退验证：故意指定不存在的模型 → HTTP 404 `model_not_found` → 自动切到 `gpt-image-2.5-sunburst` → 成功（约 **26 s**，产物约 1.06 MB），摘要中 `fallback_used=true`。
- 尺寸行为：`size` 仅作提示，服务端不稳定按请求返回（1024x1024 实测返回 1254x1254 / 1536x1024 / 1448x1086；1024x1536 精确；1536x1024 → 2172x724）。脚本会输出**实际返回尺寸**。
- 密钥扫描：技能目录内 `sk-` 模式 **0 命中**。

## 文件

- `report.md`：完整报告（配置、验证、边界、回滚）
- `run.json`：机器可读记录
- `evidence/verification.txt`：端点与生成验证明细（脱敏）

## 未覆盖项

- **未重启验证加载**：Codex 需重启才会把新技能注入会话。
- **未测多图**：`--n > 1` 的命名与返回未实测。
- **未测透明背景/其他输出格式**：`--background`、`--output-format` 未验证。
- **尺寸不保证**：服务端会重映射尺寸，需精确尺寸时应本地裁剪/缩放。
- **未测失败重试策略**：仅验证一次回退，未测超时与多次重试。
