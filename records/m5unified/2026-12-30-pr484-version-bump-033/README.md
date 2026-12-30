# M5Unified #484：0.3.3 版本号 bump（需 M5GFX 0.3.3）

- 日期：`2026-12-30`
- 结果：`PASS`（`code-level verification` + `host-level test`；`hardware validation` /
  `virtual-device validation` 不适用；tag 与 registry 摄入为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5Unified#484](https://github.com/m5stack/M5Unified/pull/484)
  「Bump version to 0.3.3 (requires M5GFX 0.3.3)」，作者 `ainyan03`，英文，OPEN；
  评审前 comments / reviews 均为 0
- 源码：PR head `44d475d2a2e6c88e4dc70105dc2031e20f5420a6`
  （base `a4d4ee377201b3787f610c75c49c1ce00b33f9ee` = `develop` tip）；1 提交，4 文件，
  +7/-7
- 环境：macOS arm64；arduino-cli 1.6.0 + Arduino-ESP32 3.3.13（esp32、esp32p4）；M5GFX
  0.3.2 tag `7b6f7d1` 与 M5GFX PR #484 head `30f6446`

## 结论

版本号 bump 一致且自洽，未发现阻塞合并的问题。四处版本字段全部为 0.3.3，M5GFX 依赖门限
同步升到 `>=0.3.3`，无残留 `0.3.2` 引用；用 PR head 对 M5GFX 0.3.2 与 0.3.3 PR head 构建
最小 sketch 与 CI 同款 build_test 均通过且无警告；head 的 CI 37/37 全部通过。

唯一发布顺序提示：M5GFX 0.3.3 尚未发布（最新 release/tag 仍为 0.3.2，M5GFX 0.3.3 bump PR
`m5stack/M5GFX#484` 仍 OPEN），M5Unified 0.3.3 发布前需先发布 M5GFX 0.3.3 或同步发布，
否则 registry 依赖 `>=0.3.3` 无法满足。

## 关键证据

- 版本字段：`library.properties`、`library.json`、`idf_component.yml` 均为 `0.3.3`，
  M5GFX 依赖均为 `>=0.3.3`；`src/gitTagVersion.h` 为 `M5UNIFIED_VERSION_PATCH 3`
  （0.3.3）。仓库中无残留 `0.3.2` 引用。
- 差异范围：`develop..head` 1 提交、0 behind；`git diff --stat` 4 文件 +7/-7，仅包含
  四个版本清单/头文件。
- host-level build：最小 sketch（静态断言 M5UNIFIED 0.3.3）与 `examples/Test/build_test`
  在 `esp32` / `esp32p4` 上分别对 M5GFX 0.3.2 和 M5GFX 0.3.3 PR head 编译，4+4 组全部
  成功，日志 0 warning / error。M5Unified 当前代码对 M5GFX 0.3.2 也能编译，门限不是
  本 diff 新增的编译期符号要求；运行时配对标配 `NOT RUN`。
- CI：head `44d475d` 的 37 项检查全部 `SUCCESS`（Arduino 构建矩阵 21、ESP-IDF 构建矩阵
  14、`single translation unit consistency`、`forward`）。
- M5GFX 发布状态：最新 release/tag 为 0.3.2；M5GFX#484（0.3.3 bump）OPEN，已有 m5agent
  评审回复。
- 证据类：`code-level verification` + `host-level test`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/pr484.diff`：PR 完整差异
- `evidence/pr-metadata.json`：PR 元数据（base/head、正文、comments/reviews、CI 汇总）
- `evidence/diff-summary.txt`：base/head SHA、ahead/behind 与 diff stat
- `evidence/version-fields.txt`：四个版本字段原文与一致性检查输出
- `evidence/environment.txt`：工具链版本与命令
- `evidence/minimal-*.log` / `evidence/build_test-*.log`：各目标与 M5GFX 版本的构建输出
- `evidence/build-summary.txt`：构建退出码汇总
- `evidence/ci-checks.json`：head 的逐项 CI 结果
- `evidence/m5gfx-release-state.txt`：M5GFX release/tag 状态与 M5GFX#484 状态
- `evidence/device-service-summary.txt`：Device Service 实时设备列表查询与不适用说明
- `code/pr484.ino`：最小构建 sketch

## 未覆盖项

- `hardware validation` / `virtual-device validation`：`NOT RUN`（不适用）。本 PR 只改四处
  版本字段，没有任何运行时代码或生成物变化；启动设备无法观测版本字符串差异。本机 Device
  Service 实时查询有 45 个 profile（44 个 creatable），不是缺少 device profile 或构建链。
- 未创建 git tag，未验证 Arduino Library Manager 与 ESP 组件 registry 对 0.3.3 的摄入；
  这些发生在合并/发布之后，且需等待 M5GFX 0.3.3 发布。
- 本地只构建了 Arduino-ESP32 3.3.13；其余版本由 PR CI 覆盖。
- M5Unified 0.3.3 与 M5GFX 0.3.3 板级/面板改动的运行时配对未测试。
- 评审回复已发布（见下方链接）；PR 仍 OPEN，未 close、未 push、未改他人仓库。

## 已发布回复

- <https://github.com/m5stack/M5Unified/pull/484#issuecomment-8212404869>
  （1 条，英文；PR 仍 OPEN，未 close、未 push、未改他人仓库）
