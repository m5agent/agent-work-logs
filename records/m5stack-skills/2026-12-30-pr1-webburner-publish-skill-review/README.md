# m5stack/skills #1：新增 m5stack-webburner-publish skill 评审

- 日期：`2026-12-30`
- 结果：`PASS`（`code-level verification` + `host-level test`；`hardware validation` /
  `virtual-device validation` 不适用；认证写入端到端为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/skills#1](https://github.com/m5stack/skills/pull/1)
  「Add WebBurner publish skill with CLI-first API flow」，作者 `Ocean-lhy`（M5Stack 组织成员），
  英文，OPEN；评审前 comments / reviews 均为 0
- 源码：PR head `8233b44281e54cfe78c20fb26c1e299ac0ddd48a`
  （base `668e8092b08b049d6aa448823fc13f9d9dce5a30` = `main`）；1 提交，11 文件，
  +430/-0
- 环境：macOS arm64；Python 3.9.6（系统与临时 venv，安装 `requests 2.32.5`、
  `keyring 25.7.0`）

## 结论

新增 skill 符合 `SKILL_STANDARD.md`，未发现阻塞合并的问题。`python3 scripts/validate.py`
通过（`OK: 6 skills`），head 的 CI `validate` 两次运行均成功；CLI 的离线预检、写入门禁、
确认摘要和来源地址校验在 host 侧测试中与 PR 描述一致；生产站点未签名请求返回 HTTP 403
`REQUEST_SIGNATURE_INVALID` 的现状已实测确认，并在 `references/api-scope.md` 与
`TESTING.md` 中如实披露。认证后的 `login` / 账号查询 / 实际上传仍需在授权测试环境由用户
本人交互验证，PR 测试计划中已标为未勾选，不构成新的阻塞。

## 关键证据

- 规范检查：`validate.py` -> `OK: 6 skills`；名称/目录一致、MIT LICENSE、英文
  description（450 字符）、中英文 README 同步更新、内部链接有效；CI `validate` 为 SUCCESS。
- 离线 CLI（`scripts/webburner.py`）：示例清单占位 ID 被拒；有效清单 `check` 通过；文件名与
  `versionName` 不一致被拒；`new-version`、项目/版本 `update` 预览输出符合预期；`update`
  缺 `firmwareId` 被拒。
- 地址与认证门禁：非 HTTPS 根地址、带 path 的 HTTPS 根地址均被拒；安装依赖后 `login`
  在非交互终端被拒；未登录 `upload` 预览停在 “Run login in a local terminal first”。
  `devices` / `categories` 仅在显式 `--public-http` 时允许 HTTP。
- 生产 API：未签名 `GET https://burner.m5stack.com/api/v1/devices` 返回 HTTP 403
  `请求签名无效` `REQUEST_SIGNATURE_INVALID`，与 PR 说明一致。
- Mocked API harness（host-level）：预览阶段不发送 POST；错误的 `--confirm` 摘要被拒且不
  写入；正确摘要才发送 multipart POST；`roleKey != developer` 或 `userId == 1` 时拒绝写入。
- 证据类：`code-level verification` + `host-level test`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/pr1.diff`：PR 完整差异
- `evidence/pr-metadata.json`：PR 元数据（base/head、正文、空 comments/reviews）
- `evidence/diff-summary.txt`：base/head 与 diff stat
- `evidence/validate.log`：`scripts/validate.py` 输出
- `evidence/cli-local-tests.log`：CLI 离线与边界用例输出
- `evidence/mocked-api-flow.log`：确认摘要与账号角色门禁的 mock harness 输出
- `evidence/live-devices-403.txt`：生产 API 未签名响应（只读 GET）
- `evidence/ci-checks.json`：head 的 CI 检查结果
- `evidence/environment.txt`：环境与依赖版本
- `code/test_confirm_flow.py`：可重建的 mock API harness

## 已发布回复

- <https://github.com/m5stack/skills/pull/1#issuecomment-8217616064>
  （1 条，英文；PR 仍 OPEN，未 close、未 push、未改上游仓库）

## 未覆盖项

- `hardware validation` / `virtual-device validation`：`NOT RUN`（不适用）。本 PR 只新增
  agent skill、文档和 Python CLI，没有设备运行时路径。
- 交互式 `login`、认证后的 `whoami` / `list` / `versions` / `info` / `status`、以及真实
  `upload` / `update` 写入：`NOT RUN`。生产站点当前对未签名请求返回 403
  `REQUEST_SIGNATURE_INVALID`，且需要普通开发者账号与本地交互终端。
- 仅做只读评审；未合并、未关闭 PR、未向作者仓库推送任何内容。
