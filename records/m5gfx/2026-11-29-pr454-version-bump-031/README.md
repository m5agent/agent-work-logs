# M5GFX #454：0.3.1 版本号 bump（develop 目标）

- 日期：`2026-11-29`
- 结果：`PASS`（`code-level verification` + `host-level test`；`hardware validation` /
  `virtual-device validation` 不适用；tag 与 registry 摄入为 `NOT RUN`）
- 工作类型：`pr-review`
- 条目：[m5stack/M5GFX#454](https://github.com/m5stack/M5GFX/pull/454)，作者 `ainyan03`，英文，
  OPEN；评审前 comments / reviews 均为 0
- 源码：PR head `c0d9d71c9ee9b0a886f15be4c6497fbcd8377f71`
  （base `91d3974b249fa4db277e1d0bd0592d2051df6b0a` = `develop` tip，合入 #452 之后）；
  1 提交，4 文件，+4/-4
- 环境：macOS arm64；Node.js 26.13.1 / npm 11.20.0；`extras/board_spec` 无外部依赖；
  本机系统 clang（C++ host tests）

## 结论

版本号 bump 一致且自洽，未发现阻塞合并的问题。PR 相对 `develop` 只多一个
`Bump version to 0.3.1` 提交，四处版本字段全部为 0.3.1 / LGFX 1.3.1；`npm run generate`
不产生工作区漂移，`npm run verify` 的 catalog 检查、Node 测试与 C++ host 测试全部通过，
PR head 的 CI 无失败项。

唯一可改进点是发布说明：正文按 PR 编号覆盖了 0.3.0 之后 42 个合入 PR 中的 33 个，未列的
9 个里 8 个是 board_spec / CI / 警告或编译期防护类改动，但 #435（ESP-IDF 6 的
`esp_driver_*` REQUIRES）属于用户可见的构建修复，未出现在 **Build** 段落，建议补一行。

## 关键证据

- 版本字段：`library.properties`、`library.json`、`idf_component.yml` 均为 `0.3.1`；
  `src/lgfx/v1/gitTagVersion.h` 为 `LGFX_VERSION_PATCH 1`（LGFX 1.3.1）。除四个清单文件外，
  `develop` 上仅有两处文档中的历史表述 "since M5GFX 0.3.0"，不需要随版本修改。
- 生成物：`npm run generate` → `generated docs for 64 board(s)`、M5GFX wiring 58、
  M5Unified pin tables 56 across 4 targets；执行后 `git status --porcelain` 为空。
- 验证：`npm run verify` → `check passed: 64 board(s), 91 resolved combination(s)`；
  Node 238 tests / 233 pass / 0 fail / 5 skipped；C++ host tests 34 programs passed。
- CI（head `c0d9d71`）：评审时 39 pass、0 fail、1 pending；发布评论前最后一项
  `esp32:esp32:esp32c5 (4.0.0)` 也已通过，共 40/40 pass。`Catalog and generated sources`、
  `host`、`translation unit consistency` 均通过。
- 发布说明覆盖：`0.3.0..develop` 共 42 个 merge commit，正文提及 33 个；未提及
  #396 / #400 / #422 / #433 / #434 / #435 / #437 / #445 / #446。

## 文件

- `report.md`：完整评审报告（范围、命令、输出、发布说明逐项对照与边界）
- `run.json`：结构化记录
- `evidence/pr454.diff`：PR 完整差异
- `evidence/pr-metadata.json`：PR 元数据（base/head、正文、空 comments/reviews）
- `evidence/diff-summary.txt`：base/head SHA、ahead/behind、diff stat 与完整 diff
- `evidence/version-fields.txt`：四个清单文件的版本字段
- `evidence/generate.log`、`evidence/verify.log`：生成与验证完整输出
- `evidence/ci-checks.json`：head 的逐项 CI 结果
- `evidence/merged-prs-since-0.3.0.txt`：`0.3.0..develop` merge commit 列表
- `evidence/release-notes-coverage.md`：未在正文出现的 PR 清单与分类

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/454#issuecomment-7249997561>
  （1 条，英文；PR 仍 OPEN，未 close、未 push、未改他人仓库）

## 未覆盖项

- `hardware validation` / `virtual-device validation`：`NOT RUN`（不适用）。本 PR 只改四处
  版本号，没有任何运行时代码或生成物变化；本机虽有 `core2` / `cores3` 等 profile，但启动
  设备无法观测版本字符串差异，虚拟设备验证没有可执行路径，而不是缺少 profile。
- 未创建 git tag，未验证 Arduino Library Manager 与 ESP 组件 registry 对 0.3.1 的摄入；
  这些发生在合并/发布之后。
- 评审时 CI 仍有 1 个 job 处于 pending，未等待其完成。
- 未审阅发布说明中既有条目的技术准确性（只做覆盖对照）；本 PR 不含这些条目的代码。
