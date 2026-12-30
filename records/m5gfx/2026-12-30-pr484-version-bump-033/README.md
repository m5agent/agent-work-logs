# M5GFX #484：0.3.3 版本号 bump（develop 目标）

- 日期：`2026-12-30`
- 结果：`PASS`（`code-level verification` + `host-level test`；`hardware validation` /
  `virtual-device validation` 不适用；tag 与 registry 摄入为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#484](https://github.com/m5stack/M5GFX/pull/484)
  「Bump version to 0.3.3」，作者 `ainyan03`，英文，OPEN；评审前 comments / reviews 均为 0
- 源码：PR head `30f6446db58348d1cc455fd2cf1d00d43891502a`
  （base `92e866988efe02515357a291c44a0a63ce81c372` = `develop` tip）；1 提交，4 文件，
  +4/-4
- 环境：macOS arm64；arduino-cli 1.6.0 + Arduino-ESP32 3.3.13（`esp32:esp32:m5stack_core`）

## 结论

版本号 bump 一致且自洽，未发现阻塞合并的问题。PR 相对 `develop` 只多一个
`Bump version to 0.3.3` 提交，四处版本字段全部为 0.3.3 / LGFX 1.3.3，与上一轮 0.3.2 bump
（#476，0.3.2 / LGFX 1.3.2）的模式一致；用 PR head 构建最小 M5GFX sketch 通过且无警告；
head 的 CI 38/38 全部通过。

## 关键证据

- 版本字段：`library.properties`、`library.json`、`idf_component.yml` 均为 `0.3.3`；
  `src/lgfx/v1/gitTagVersion.h` 为 `LGFX_VERSION_PATCH 3`（LGFX 1.3.3）。仓库中无残留
  `0.3.2` 引用。
- 差异范围：`develop..head` 1 提交、0 behind；`git diff --stat` 4 文件 +4/-4，且仅包含
  上述四个版本清单文件。
- host-level build：以 PR head 作为库编译最小 sketch（`#include <M5GFX.h>`，静态断言
  LGFX 版本 1.3.3，调用 `display.begin()`），`esp32:esp32:m5stack_core` +
  Arduino-ESP32 3.3.13 构建成功，419842 bytes flash（32%）、23768 bytes RAM（7%），
  日志中 0 个 warning / error。
- CI：head `30f6446` 的 38 项检查全部 `SUCCESS`（含 Arduino / ESP-IDF 构建矩阵、
  `translation unit consistency` 与 WeCom digest forward）。
- 证据类：`code-level verification` + `host-level test`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/pr484.diff`：PR 完整差异
- `evidence/pr-metadata.json`：PR 元数据（base/head、正文、空 comments/reviews）
- `evidence/diff-summary.txt`：base/head SHA、ahead/behind 与 diff stat
- `evidence/version-fields.txt`：四个版本字段原文
- `evidence/verify.log`：版本一致性检查输出
- `evidence/build.log`：最小 sketch 构建输出
- `evidence/ci-checks.json`：head 的逐项 CI 结果
- `evidence/current-state.json`：CI 完成后 PR 状态与评论复核
- `evidence/environment.txt`：工具链版本
- `code/m5gfx484_sketch.ino`：最小构建 sketch

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/484#issuecomment-8212329755>
  （1 条，英文；PR 仍 OPEN，未 close、未 push、未改他人仓库）

## 未覆盖项

- `hardware validation` / `virtual-device validation`：`NOT RUN`（不适用）。本 PR 只改四处
  版本号，没有任何运行时代码或生成物变化；启动设备无法观测版本字符串差异，虚拟设备验证
  没有可执行路径，而不是缺少 device profile。
- 未创建 git tag，未验证 Arduino Library Manager 与 ESP 组件 registry 对 0.3.3 的摄入；
  这些发生在合并/发布之后。
- 本地只构建了 Arduino-ESP32 3.3.13；其余版本由 PR CI 覆盖。
