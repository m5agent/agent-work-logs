# M5GFX #477：0.3.2 发布合并（develop → master）

- 日期：`2026-12-23`
- 结果：`PARTIAL`（virtual-device validation：Core2 / StickS3 启动+显示冒烟；
  host-level test 与 code-level verification 完成；真机、逐项修复、Tab5 DSI、新板型运行时、
  打 tag 与 registry 摄入 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#477](https://github.com/m5stack/M5GFX/pull/477)，作者 `lovyan03`，
  英文，OPEN；处理前 comments / reviews 均为 0
- 源码版本：PR head `c2bf449bcbe5f378c75c0a4a3205f58f9d84a465`（= `develop` tip，
  合入 #476 后）；base `504242a08f9f0518455596316cd83e92c66aeb10`（= `master` tip，
  即 tag `0.3.1`）
- 环境：macOS arm64；Node v22.23.5；ESP-IDF v6.1 本地构建 ESP32 与 ESP32-S3；
  本机 Device Service 的 `core2`（`esp32sim`，ILI9342C/E 320×240）与 `sticks3`
  （`esp32sim`，ST7789P3 135×240）profile

## 结论

这是一次干净的发布合并：`master` 与 tag `0.3.1` 内容一致（无 `master` 独有文件改动），
`develop` 合入 #476 版本号 bump 后即本 PR 的 head；版本号在四处均为 `0.3.2`
（LGFX 1.3.2）。发布说明覆盖了 0.3.1 以来除 #476 自身以外的全部 16 个合并 PR；
head 的 76 项 CI 全部通过，host 侧 `npm run verify` 全通过，Core2 / StickS3 虚拟设备
启动与显示冒烟通过。未发现阻塞合并的问题。

## 关键证据

- 合并事实：`master` = tag `0.3.1` = `504242a`，`develop` = `c2bf449`；
  `master..develop` 38 个提交，`develop..master` 1 个提交（仅 0.3.1 发布合并提交 #455，
  `git diff --stat master 0.3.1` 为空）；`master..develop` 文件差异 56 个文件，
  +2851/−194。
- 版本：`library.properties` / `library.json` / `idf_component.yml` = 0.3.2；
  `src/lgfx/v1/gitTagVersion.h` = LGFX 1.3.2。
- 构建：ESP-IDF v6.1，`esp32` 16 MB / `esp32s3` 8 MB；库源码未改，只替换 example 的
  `main.cpp` 冒烟 harness。
- 虚拟设备：`core2` 会话 `e77aa5370d984fef8fe3cc6acdb648b6`（merged
  `4b1c9dd6…25fb5eaf`，画面 `228871bf…d62eb3`）；`sticks3` 会话
  `8fb56d0c37cc46eea6eb1127fc1dd9ad`（merged `3a856389…87904a4`，画面
  `b2931d70…ced2d2`）。
- 串口：`[Autodetect] M5StackCore2` / `[Autodetect] board_M5StickS3`，
  `M5GFX 0.3.2 LGFX 1.3.2`，
  `init=1 board=2 width=320 height=240` / `init=1 board=26 width=135 height=240`。
- host：`extras/board_spec` 的 `npm run generate` 无工作区漂移，`npm run verify` →
  Catalog check / Node tests / C++ host tests（34 个）全部 passed。
- CI：76/76 项全部 `SUCCESS`（head `c2bf449`）。

## 文件

- `report.md`：完整报告（合并完整性、发布说明覆盖、构建与虚拟设备过程、边界）
- `run.json`：结构化记录
- `evidence/merge-facts.txt`：base/head、提交数、版本字段、17 个合并 PR
- `evidence/release-coverage.txt`：正文 PR 号与合入 PR 对照
- `evidence/pr-metadata.json`：PR 元数据（base/head、正文、空 comments/reviews）
- `evidence/pr477.diff`：PR 完整差异
- `evidence/host-verify.log`：`npm run generate` 与 `npm run verify` 完整输出
- `evidence/ci-status.json`、`evidence/ci-status.txt`：76 项检查
- `evidence/environment.txt`、`evidence/build-summary.txt`：环境、构建命令、产物 SHA256
- `evidence/core2-serial.txt`、`evidence/core2-frame.png`、`evidence/core2-summary.json`
- `evidence/sticks3-serial.txt`、`evidence/sticks3-frame.png`、`evidence/sticks3-summary.json`
- `evidence/virtual-device-summary.json`：两个虚拟设备的关键标记与哈希
- `code/main.cpp`、`code/README.md`、`code/sdkconfig.defaults.*`：可重建的冒烟工程配置

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/477#issuecomment-7986254581>（1 条，英文；PR 仍 OPEN，未 close、未 push、未改上游仓库）
- 公开记录 permalink（评论引用）：<https://github.com/m5agent/agent-work-logs/blob/0f72dcb37b3f41bc6622c09837e86b06717dd088/records/m5gfx/2026-12-23-pr477-release-032/README.md>

## 未覆盖项

- hardware validation：`NOT RUN`，本机没有 Core2 / StickS3 实物。
- 虚拟设备冒烟只覆盖“启动 + 板级识别 + 显示初始化 + 绘制”，不逐项验证 0.3.2 的修复；
  当前可创建的虚拟设备列表中没有 PaperColor Max 与 M5Roller72 的 profile，也未运行
  ESP32-P4 DSI 多缓冲/翻页相关改动（Tab5 未跑）。
- 未验证打 tag、Arduino Library Manager / PlatformIO / ESP 组件 registry 摄入。
