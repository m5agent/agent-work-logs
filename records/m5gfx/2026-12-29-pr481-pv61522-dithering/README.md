# M5GFX #481：PV61522 六色电子纸 mode-aware dithering 只读评审

- 日期：`2026-12-29`
- 结果：`PASS`（`host-level test` + build/`code-level verification`；`hardware validation` 与
  `virtual-device validation` 为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#481](https://github.com/m5stack/M5GFX/pull/481)
  「feat(panel): Add mode-aware dithering support for the PV61522 panel」，
  作者 `thomas-top`，英文，OPEN；评审前 comments / reviews 均为 0
- 源码版本：PR head `28f98e810bc09ddface3308f1db2e9dd132a4bc4`
  （base `51114dee0a17cf212f521151754777d6287c2b19` = `develop` tip）；1 提交，3 文件，
  +1128/-34
- 环境：macOS arm64；Apple clang 21.0.0（以 `g++ -std=c++11` 编译 host harness）；
  Arduino CLI 1.6.0 / M5Stack esp32 core 3.3.10-a；SDL2 2.32.72（SourceCheck）

## 结论

未发现阻塞合并的问题。改动只影响 PV61522（`board_M5PaperColorMax` 的 1200×1600 面板）驱动，
新增 mode-aware 量化/误差扩散、跨行与横向分块的连续扫描线状态机、透明度回退及 PSRAM 分配失败
回退。以真实 PR head 源码在 host 上编译并驱动实际 `Panel_PV61522`/`Panel_PV61522_dither.inl`
实现，476 项检查全部通过：LUT、全部 65,536 个 RGB565 最近色映射、row-by-row / 横向 chunk /
上下相邻图像与单次整图输出一致、旋转 0..3 逻辑像素输出一致、`writePixels` 与 `writeImage`
一致、透明度像素不被覆盖、文本保护、基本绘图保持原始最近色映射、模式切换/旋转刷新未决流、
分配失败回退最近色且无泄漏。新增扩散缓冲实测 19,212 B（18.76 KiB），与描述中的约 18.8 KiB
一致。PR CI 38/38 全部成功；本地 SourceCheck 与 S3 最小 sketch 构建通过。

证据等级：`host-level test`（实际驱动 head 面板实现，外设/FreeRTOS/PSRAM 为最小 host stub）
＋ build/`code-level verification`。

## 关键证据

- Host regression harness：`evidence/host-harness-output.txt`
  （476 checks, 0 failures；可重建工程见 `code/`）。
- PR 元数据与 CI：`evidence/pr-metadata.json`、`evidence/ci-checks.tsv`、
  `evidence/ci-summary.txt`（Arduino 21/21、ESP-IDF 15/15、SourceCheck 1/1、WeCom 1/1）。
- 构建与静态检查：`evidence/sourcecheck.txt`、`evidence/arduino-build.txt`。
- 虚拟设备 profile 实时清单摘要：`evidence/device-profiles-summary.txt`
  （45 个 profile，无 `papercolor-max` / PV61522 / 1200×1600；`papercolor` 为 400×600
  E Ink Spectra 6、走 `Panel_ED2208`，不是本 PR 的 `Panel_PV61522` 路径）。
- 代码位置：`Panel_PV61522.inl:73` 初始化与缓冲分配、`:167` 流收尾、`:185` 行处理、
  `:322` `writeImage`、`:421` `writePixels`、`:621` `refresh`；`Panel_PV61522_dither.inl:17`
  调色板、`:95` quality 匹配、`:489` 映射/扩散、`:543` 文本保护、`:645` 扫描行核心。

## 文件

- `report.md`：完整评审报告、复现步骤与边界
- `run.json`：结构化记录
- `evidence/`：PR 元数据、CI、构建/静态检查、设备清单摘要、host harness 输出
- `code/`：可重建 host harness 与运行脚本

## 未覆盖项

- `hardware validation`：`NOT RUN`（无 M5PaperColorMax / PV61522 实机；面板时序、刷新波形、
  实际六色光学表现与色彩标定均未在硬件上验证）。
- `virtual-device validation`：`NOT RUN`。实时虚拟设备列表 45 个 profile 中没有
  `papercolor-max` / PV61522 / 1200×1600 profile；唯一 `papercolor` profile 是 400×600
  E Ink Spectra 6，源码走 `Panel_ED2208`（`src/board_detect/m5/esp32s3_construct.inl:687`），
  而本 PR 只改 `Panel_PV61522`（同一文件 `:652` 仅用于 `board_M5PaperColorMax`）。因此没有
  可执行的虚拟设备路径，未创建虚拟设备会话。
- 渲染颜色准确度/主观效果：`NOT RUN`；host harness 只比较输出 wire code、流状态与回归一致性，
  不测量真实色域或抖动视觉质量，调色板数值本身需要实机确认。
- 仓库内没有随 PR 新增针对该抖动实现的回归测试；本次用外部 host harness 覆盖。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8178768465>
  （1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）
