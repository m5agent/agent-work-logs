# M5GFX #456 follow-up: does `develop`'s frame-buffer API let the app drop its local patch?

- 日期：`2026-11-30`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/M5GFX/issues/456>（作者 ainyan03 的新评论，对应 <https://github.com/m5stack/M5GFX/pull/457>）
- 源码版本：`m5stack/M5GFX` `develop` @ `95053731739d1bd5181a4bf98dda447b36293318`（#457 merge）；`m5stack/M5Unified` 0.3.1 @ `fb20bf98cf73416bf15e004cd4b2237972900f7d`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service 的 `tab5` profile（`esp32sim`、`m5stack-tab5`、720x1280、32 MiB PSRAM、16 MiB flash）；无实机

## 结论

作者在 #457 合并进 `develop` 后询问：用 `M5.Display.setBufferCount(2)` + `panel->getBuffer(1)` + `panel->getPanelHandle()` 能否丢掉本地补丁。结论是**只能丢掉一部分**：

- 支持的部分：在 `M5.begin()` 之前请求 2 块缓冲，`develop` 会按请求在自动识别的 Tab5 面板上分配两块（`getBufferCount()==2`，`b1-b0 = 1,843,264 B`），并提供公开的 `getBuffer(1)` 与 `getPanelHandle()`；用 `esp_lcd_panel_draw_bitmap()` 翻到任一块都能改变屏幕。原先必须通过派生结构体读取 `_disp_panel_handle` 的做法可以去掉，`num_fbs = 2` 的构建补丁也可以去掉。
- 不支持的部分：M5GFX 自己的绘制目标仍固定为 buffer 0（`panel->getBuffer() == getBuffer(0)`），`_lines_buffer` 仍是 protected，`develop` 没有 `setDrawBuffer()` 或等价的公开重绑定接口。原 issue 里本地补丁的第三件事——把行表指向另一块缓冲，使 M5GFX 画到后台缓冲——没有替代品。若应用完全改成「画进 `M5Canvas`，再拷到 `getBuffer(1)`」，补丁可以整体去掉；若仍依赖 `M5.Display` 直接绘制到后台缓冲，则还不能。

## 关键证据

- 构建：`develop` `9505373` + M5Unified 0.3.1 编进 `esp32:esp32:m5stack_tab5`，16 MiB merged BIN `0d75f096e3c55462201e680b9eaf7c18b03ed594b48154bc919e96168430872e`。
- 运行（`esp32sim`，`m5stack-tab5`，session `3e3e2ba6c4374045910f2828e66013e2`）：
  - `M5.Display.setBufferCount(2)` 在 `M5.begin()` 之前调用：`requested=2 allocated=2 b0=0x48000a40 b1=0x481c2a80 b2=0x0 handle=0x4ff3e520`，PSRAM 减少 `3,687,180 B`。
  - `M5.Display.fillScreen(0x001F)` 后 buffer 0 首像素为 `0x001f`、buffer 1 仍全 0，`getBuffer()` 始终等于 buffer 0 → M5GFX 绘制目标没有跟随第二块缓冲。
  - 往 buffer 1 写四象限并 `draw_bitmap(..., b1)`，截帧为红/绿/蓝/白四象限（`0525ce42…`）；`fillScreen(0xF81F)` 后翻到 buffer 0，截帧全品红（`1ac6b8dc…`），buffer 1 校验和未变。
- 代码：`develop` 中 `Panel_FrameBufferBase::_lines_buffer` 仍为 protected，`Panel_DSI` 只新增 `config_detail_t::fb_num`、`getBuffer(index)`、`getBufferCount()`、`getPanelHandle()`；全树无 `setDrawBuffer`/`setFrameBuffer`。

## 文件

- `report.md`：完整报告与命令
- `run.json`：结构化记录
- `evidence/`：串口日志、两帧 PNG、帧颜色分析
- `code/probe_dev.ino`：本次探针

## 未覆盖项

- 实机 Tab5：`NOT RUN`（本机无实机）。
- 绘制目标切换：`develop` 无此 API，未执行；行表重建与写入事务边界只在源码层面确认。
- `Panel_LT8912B`、IDF 6.x 运行时、CoreP4X / StamP4XHub：`NOT RUN`。
- 翻页节奏与撕裂：未测量（只验证单帧切换）。
