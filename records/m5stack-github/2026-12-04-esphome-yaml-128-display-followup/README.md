# m5stack/esphome-yaml #128 — display-noise follow-up and PR #7 workaround

- 日期：`2026-12-04`
- 结果：`PARTIAL`
- 工作类型：`issue_followup`
- 问题来源：https://github.com/m5stack/esphome-yaml/issues/128#issuecomment-7393302514
- 源码版本：`logical-and/esphome@66e1e90c00917b0ae1ff6ae73e4f1f91907b2f90`（PR #7 head，base `m5stack/esphome@feat-voice-pyramid`）
- 环境：macOS host；本机 Device Service `atoms3r` profile（`esp32sim`，runtime commit `4b3dc9c5`，`st7735s`）；ESPHome 2026.11.2 / 2026.10.2 构建证据沿用 PR #7 复核；无物理 AtomS3R
- 已发回复：https://github.com/m5stack/esphome-yaml/issues/128#issuecomment-7394094120

## 结论

新评论报告的第二个问题（`m5_atoms3_voice_ui` 在 ESPHome 2026.11 下编译通过但屏幕只有噪声）
与灯效编译失败同属 2026.11 的上游 API 变更。显示侧的旧调用使用带 `ColorOrder` 的
`draw_pixels_at()`；2026.11 中该重载回退到基类逐像素路径，`MipiSpiBuffer::draw_pixel_at()`
只写缓冲区，而组件使用 `update_interval: never`，因此没有帧被推到面板。PR #7 改为不带
`ColorOrder` 的重载，重新进入 `mipi_spi` 的块拷贝路径。

PR #7 的两处改动已复核，无需变更请求。评论给出的 workaround 分支 head 与 PR head 一致
（`66e1e90`）；顶层 `external_components` 在包之后应用，确实覆盖包内的
`m5stack/esphome@feat-voice-pyramid` 源，可作为合并前的临时办法。

## 关键证据

- 构建（沿用 PR #7 复核，未在本次重复）：两组件 + ST7735 最小配置在 ESPHome 2026.11.2
  与 2026.10.2 均通过。
- 虚拟设备（本次新会话 `79958a079ea4444fa1738c65eea80a6b`）：`atoms3r` / `st7735s`，
  固件 `cf33f999...`（2026.11.2），`setup()` 成功、UI timer 初始化；
  `/machine/board/panel` 的 `frames` 计数在 10 秒内从 1328 增至 6512，说明帧持续被推到面板。
- 画面：`frame.png` 仍为 128×128 纯黑（125 B，SHA256
  `7659100791b0b0d9d5707576f6d04cdae4e769ae4ba3034169540fe3990efae5`），未能视觉确认动画。
- workaround 优先级：本地 package/main 双源顺序测试显示主配置源位于包源之后；ESPHome
  逐个 `install_meta_finder(insert(0))`，后处理的主配置源优先。

## 文件

- `report.md` — 完整分析、代码路径、构建/运行证据和边界
- `run.json` — 结构化记录
- `evidence/panel-frames.txt` — 新会话 panel `frames` 采样
- `evidence/serial.txt` — 新会话串口
- `evidence/frame.png` — 新会话最后一帧（纯黑）
- `evidence/session-summary.json` — 会话与 runtime identity 摘要
- `evidence/external-components-order.txt` — package/main 源顺序测试输出

## 未覆盖项

- 物理 AtomS3R + Voice Pyramid：`NOT RUN`（本机无设备）。评论作者的硬件结果覆盖动画与灯色。
- 模拟器画面动画：`NOT RUN`，帧捕获为纯黑，无法确认启动/待机动画。
- 完整 factory YAML（含 `esphome-audio-stack`）在 2026.10.2 的重建：`NOT RUN`。
- LED 颜色、音频、触摸：`NOT RUN`。
- 旧代码与新代码的运行时 A/B（panel `frames` 是否在旧路径不增长）：`NOT RUN`；旧路径结论来自
  代码级核对。
