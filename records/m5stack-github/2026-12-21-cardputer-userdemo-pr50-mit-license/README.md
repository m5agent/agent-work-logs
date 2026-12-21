# m5stack/M5Cardputer-UserDemo PR #50：恢复 Cardputer ADV 的 MIT LICENSE

- 日期：`2026-12-21`
- 结果：`PASS`（code-level verification；仅文档/许可文件变更，运行时验证不适用）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Cardputer-UserDemo/pull/50（作者 Forairaaaaa，M5Stack 组织成员，open，此前无评论）
- 源码版本：base `CardputerADV` @ `9d7190317d49ff87fa98db345b049ed77c5a1780`；PR head `94a769acffc1ff41de67a71be8e9e1c3b65efea7`
- 环境：macOS；GitHub API + tarball 哈希对比；无需设备/模拟器

## 结论

PR 在 `CardputerADV` 分支恢复根 `LICENSE` 并在 README 增加 License 段落，仅改动 `LICENSE`（+21）和 `README.md`（+5）。恢复的 LICENSE blob `1d9087fa497adeed3e404e40193b4d7f37123013`（1063 字节，SHA256 `586c63f9…076ff0f`）与 `main` 及 #27 合并前主分支 `f3169b0` 完全一致，确认是原 MIT 文本而非新写许可。README 的 `[MIT License](LICENSE)` 相对链接目标存在。

限制：PR 不改动既有 `ADV-V0.3` tag（`452db44`），该 tag 仍无根 LICENSE；图片资源头（如 `logo.h`）与 `EspHal.h` 仍无许可声明，这些是 #49 中留给维护者的许可范围问题，本 PR 未涉及，也不构成法律意见。

## 关键证据

- PR 变更文件：仅 `LICENSE`、`README.md`（GitHub API）。
- 哈希一致：PR head / `main` / #27 前父提交 `f3169b0` 的 `LICENSE` blob 均为 `1d9087fa497adeed3e404e40193b4d7f37123013`。
- 缺失确认：`CardputerADV` 与 `ADV-V0.3` 上 `LICENSE` 均 404。
- 源码声明：tag 与 PR head 均有 72 个文件带 `SPDX-License-Identifier: MIT`；`EspHal.h` 与生成的 `logo.h` 无许可头。
- 详见 `evidence/verification.txt`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/verification.txt`：API 查询、blob 哈希与 grep 结果
- `patches/`：不适用（仅评审）
- `code/`：不适用（仅评审）

## 未覆盖项

- 运行时/设备验证：`NOT RUN`，文档与许可文件变更无运行时行为。
- 许可范围、素材/商标授权与 GPL/LGPL 合规判断：非本 PR 范围，仍需 M5Stack 维护者/法务确认（见 #49）。
- `ADV-V0.3` tag 上的根 LICENSE 与资源/`EspHal.h` 头部声明：本 PR 未处理。
