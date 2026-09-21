# uiflow-code-test Skill 中台地址迁移并在内部 Skill Hub 发布

- 日期：`2026-09-21`
- 结果：`PASS`（单行地址迁移 + Hub 发布 + 回读一致 + 新旧地址可用性核对）
- 工作类型：`code_change`（Skill 配置变更 + 内部分发）
- 问题来源：用户要求从 Skill Hub 安装 `uiflow-code-test`，把其中已停用的中台地址改为当前中台地址后同步回 Hub
- 环境：Apple Silicon macOS；内部 Skill Hub；Codex 全局 Skill 目录 `~/.codex/skills`
- 涉及对象：Hub Skill `uiflow-code-test`（发布前 updateCount=1 → 发布后 =3）

## 结论

1. 从内部 Skill Hub 安装 `uiflow-code-test` 到 `~/.codex/skills/uiflow-code-test`（2 个文件：`SKILL.md`、`agents/openai.yaml`）。
2. 该 Skill 只有一处中台地址，且指向**已停用的旧中台**：`SKILL.md` 第 15 行（默认中心 URL）。已改为当前中台地址，
   **改动仅此一行**，其余内容与 `agents/openai.yaml` 逐字未变。
3. 发布前用 skill-creator 的 `quick_validate.py` 校验通过（`Skill is valid!`），归档为单顶层目录 + 根部 `SKILL.md`。
4. 上传 Hub 返回 **HTTP 201**；回读 Hub 下载包解包后与本地安装目录**递归 diff 完全一致**，
   `SKILL.md` sha256 = `e0a1cb15…642a`，包内已无旧地址。
5. 地址可用性实测：新中台 `/health` 返回 HTTP 200（`ok=true, version=0.1.6`）；旧中台连接失败，与“老地址不再使用”一致。

## 关键证据

- `evidence/hub-publish-and-readback-summary.txt`：改前/改后哈希、diff 摘要、上传状态码、服务端元数据、回读比对结果（地址按脱敏规则写作 `<old-center-url>` / `<new-center-url>`）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：发布与回读验证摘要

## 未覆盖项

- 未在真机上跑一次 `uiflow-code-test` 的完整流程（本次只做地址迁移与分发验证）；新地址本身在本记录当天已有实机烧录任务成功使用。
- 未逐一回读 Hub 上全部 17 个 Skill 的地址；已抽查 `device-test-center`（已是新地址）及其它小体积 Skill（无地址）。
- 本地已安装副本需重启 Codex App 才会生效，本次未重启验证。
