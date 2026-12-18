# m5stack/esphome-yaml PR #150 Fix color of printed values to black

- 日期：`2026-12-18`
- 结果：`PASS`（build + host-level test + code-level verification；virtual-device validation / physical hardware `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/150>
- 源码版本：`m5stack/esphome-yaml` PR #150 head `0fb00c61e16cc36500e7933f3304542d9bc05680`（base main `5aee91f68bcb5fb11a54a77591eb620708b1d616`）
- 环境：macOS arm64 主机；ESPHome `2026.11.3` Docker 镜像（真实 ESP32-S3 factory 构建）、ESPHome `2026.11.2` host 平台 + SDL 显示（主机渲染 A/B）；本地 Device Service profile 列表 43 项，无 `air-quality-v1-rev1` profile

## 结论

PR #150 在 `common/air-quality-v1-rev1-base.yaml` 的 `main_page`、`detail_page`、
`about_page` 全部 31 处 `it.print` / `it.printf` / `it.strftime` 调用中显式传入
`Color::BLACK`，修复了单色电子纸默认文字颜色为 `COLOR_ON`（白色）导致文字只显示为
浅灰描边、不可读的问题。无阻塞项，建议合并。

根因：ESPHome 的 `Display::print/printf/strftime` 无颜色重载使用 `COLOR_ON`，而
`COLOR_ON` 是白色 `(255,255,255,255)`；`epaper_spi` 的 `clear()` 同样用 `COLOR_ON`
填充白色缓冲，且 `color_to_mono()` 将 luma ≥ 128 映射为白。字体抗锯齿边缘与默认
`COLOR_OFF` 黑色背景按覆盖度混合，满覆盖像素为白色（与白底相同），只有边缘灰阶低于
阈值时变黑，最终呈现很淡、不可读的轮廓。`Color::BLACK` 使满覆盖像素走黑色墨水，文字
变为实心黑色。

## 关键证据

- 构建：ESPHome 2026.11.3 `esphome config` → `Configuration is valid!`；`esphome compile`
  → `Successfully compiled program.`，RAM 40.6%、Flash 35.1%，`firmware.factory.bin`
  1,447,680 bytes，SHA-256 `060b398b6e4edd7f8af34dac3efc38a09b891c07d7443592f4403304d628fd8d`。
- 主机渲染 A/B（ESPHome 2026.11.2 host + SDL，200×200，同一字体与 lambda，白底模拟电子纸）：
  base main/detail 页分别有 2257 / 4046 个非白像素、15 级灰色（仅轮廓）；PR head
  分别为 4831 / 5720 个黑像素、仅黑白两色（实心黑字）。图像见 `evidence/base-*.png`
  与 `evidence/pr-*.png`。
- 源码位置：`common/air-quality-v1-rev1-base.yaml` 第 248-289 行共 31 处调用全部带
  `Color::BLACK`；ESPHome 默认颜色链见 `evidence/source-notes.txt`。
- 虚拟设备：本机 Device Service 的 43 个 profile（含 papercolor/papermono/paperdiy/
  papers3/m5paper 等电子纸设备）均不等同于 Air Quality V1.1 的 ESP32-S3 + Waveshare
  1.54in-v2 epaper SPI 自定义硬件，无法创建匹配虚拟设备，故 virtual-device validation 未执行。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建/配置摘要、主机渲染对比图、根因源码笔记与 SHA256SUMS
- `code/preview-base.yaml`、`code/preview-pr.yaml`、`code/repro.md`：可重建的主机渲染 A/B 工程

## 未覆盖项

- **physical hardware `NOT RUN`**：没有 Air Quality V1.1 实机，未观察真实电子纸刷新波形、
  对比度和全页刷新效果。
- **virtual-device validation `NOT RUN`**：无匹配 profile（见上）。
- **about_page 主机渲染未截图**：主机预览需 Wi-Fi/API stub，未纳入；但其 8 处文本调用
  已随真实 ESP32 固件编译并通过 31 处全量 `Color::BLACK` 检查。
- 未在 ESPHome 2026.12.x 上单独编译（本次以 `2026.11.3` 验证；改动仅使用长期存在的
  `Color::BLACK` 重载）。
