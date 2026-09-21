# uiflow-code-test Skill 中台地址迁移与 Hub 发布：完整报告

## 1. 任务背景

用户要求：从内部 Skill Hub 安装 `uiflow-code-test`，检查 Skill 内的服务端地址，若存在旧中台地址则改为当前中台地址，
然后把修订版同步回 Hub。

## 2. 环境与接口

| 项 | 值 |
| --- | --- |
| 工作站 | Apple Silicon macOS |
| Skill Hub | 内部 Skill Share 服务（地址记作 `<hub-url>`） |
| Hub 接口 | `GET /api/skills`、`GET /api/skills/{id}`、`GET /api/skills/{id}/download`、`POST /api/skills/upload`（multipart `archive`）、`GET /llms.txt` 实时指南 |
| 本地 Skill 目录 | `~/.codex/skills`（Codex 只从这里加载全局 Skill） |
| 设备中台 | 新地址记作 `<new-center-url>`（旧地址记作 `<old-center-url>`，已停用） |

## 3. 执行过程

1. **发现**：`GET /llms.txt` + `GET /api/skills` 确认 Hub 共 17 个 Skill，其中 `uiflow-code-test` 即目标 Skill
   （描述为通过设备中台验证 UIFlow2 MicroPython 代码）。
2. **安装**：`GET /api/skills/uiflow-code-test/download` 下载 zip，解包后整体复制到 `~/.codex/skills/uiflow-code-test`，
   保留原始顶层目录结构（2 个文件）。
3. **定位地址**：全目录正则扫描 IPv4，只有 1 处：`SKILL.md` 第 15 行 `Default center URL`，值为旧中台。
4. **修改**：仅替换该 URL 的主机部分为当前中台地址；替换前断言匹配次数为 1，替换后复查旧地址残留 = 0。
   `agents/openai.yaml` 与其余正文未改动。
5. **校验**：`skill-creator/scripts/quick_validate.py <skill-dir>` 输出 `Skill is valid!`；
   打包为只含 `uiflow-code-test/` 单一顶层目录、根部有 `SKILL.md` 的 zip。
6. **发布**：`POST /api/skills/upload`（multipart 字段 `archive`）返回 **HTTP 201**，服务端元数据
   `id=uiflow-code-test, fileCount=2, updateCount=3, updatedAt=2026-09-21T07:56:45Z`。
7. **回读验证**：重新 `GET /api/skills/uiflow-code-test/download`（HTTP 200，3975 B），在独立目录解包，
   与本地安装目录递归 `diff` **完全一致**；`SKILL.md` sha256 `e0a1cb15…642a`；下载包内只出现新中台地址。
8. **地址可用性**：新中台 `/health` → HTTP 200（`ok=true, version=0.1.6`）；旧中台 `/health` → 连接失败。

## 4. 假设与实际结论

- 假设：Skill 内可能残留旧中台地址。实际：仅 1 处，且是默认中心 URL。
- 假设：旧地址只是“换了机器”。实际：旧地址已完全不可达（连接失败），因此把地址留在 Skill 里会直接导致调用失败。
- 本次未发现其它 Skill 使用旧地址：`device-test-center`（Hub 版）已是新地址；抽查的几个小体积 Skill 无地址。

## 5. 影响面与回滚

- 影响面：Hub 上 `uiflow-code-test` 的默认中心 URL；以及本机安装副本。不影响其它 Skill、不影响设备中台。
- 回滚：Hub 会为同名 Skill 保留服务端备份与更新历史，可用上一版归档恢复；本地副本可直接重新从 Hub 下载。
- 已知副作用：同一内容被上传两次（命令里重复调用了一次上传），`updateCount` 由 1 变为 3；内容一致，无功能影响。

## 6. 未覆盖项与风险

- 未用重启后的 Codex 实际触发该 Skill，验证“加载后行为”；本地安装副本需重启 App 才生效。
- 未对全部 17 个 Hub Skill 做地址抽查（仅抽查了与中台相关的几个）。
- Skill 正文中关于 Tough/ENV III 的引脚、寄存器地址等未复核（不属于本次地址迁移范围）。
