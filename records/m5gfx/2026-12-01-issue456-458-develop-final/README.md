# M5GFX #456: PR #458 on `develop` replaces the last Tab5 page-flip patch

- 日期：`2026-12-01`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/M5GFX/issues/456>（作者 ainyan03 的评论，承接 <https://github.com/m5stack/M5GFX/pull/458>）
- 源码版本：`m5stack/M5GFX` `develop` @ `d18d0bcb28e1c205d2d4f936bfae12984b0a3c86`（#458 merge）；`m5stack/M5Unified` 0.3.1 @ `fb20bf98cf73416bf15e004cd4b2237972900f7d`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service 的 `tab5` profile（`esp32sim`、`m5stack-tab5`、720x1280、32 MiB PSRAM、16 MiB flash）；无实机

## 结论

作者在 #458 合并后询问：用 `develop` 的 `setDrawBuffer()` / `setVisibleBuffer()` 能否让应用丢掉最后两处本地改动——重指 `_lines_buffer`，以及自己调用 `esp_lcd_panel_draw_bitmap()`。答案是可以。在合并后的 `develop` `d18d0bc` 上，作者给出的循环（`setBufferCount(2)` → `setDrawBuffer(back)` → 绘制 → `setVisibleBuffer(back)` → `back ^= 1`）在自动识别的 Tab5 路径上按原样工作，探针只用公开 API，没有访问 `_lines_buffer`，也没有直接调用 `esp_lcd_panel_draw_bitmap()`。

6 个逐帧抓取的画面都与该轮绘制内容一致（背景色在角上、中心矩形色在中心），且绘制后台缓冲时前台缓冲的校验值不变；紧循环 60/60 次换页返回 true。结论层级为 **virtual-device validation**；实机撕裂、实际帧率、P4 rev3 的 VSYNC 路径仍未验证。

前提是 #458 已经在 `develop`：PR head `e002025` 与合并提交 `d18d0bc` 之间的 GitHub compare 无文件差异，因此本次测的就是评审过的同一棵树。

## 关键证据

- 构建：`d18d0bc` + M5Unified 0.3.1 编进 `esp32:esp32:m5stack_tab5`，16 MiB merged BIN SHA256 `5ec56e50…`。
- 分配：`requested=2 allocated=2`，`b0=0x48000a40`、`b1=0x481c2a80`，handle 非空。
- 逐帧（6 轮）：每轮 `setDrawBuffer(back)=true`、`getBuffer()==getBuffer(back)`、`setVisibleBuffer(back)=true`，且另一块缓冲的校验值在整轮前后不变；`setVisibleBuffer` 单次 5,315–11,293 µs。
- 抓帧：`frame_0..5.png` 的 (8,8) 与中心像素分别等于该轮背景色/矩形色，6/6 匹配。
- 紧循环：60 次换页 60 true、0 false，`setVisibleBuffer` 12,321–12,403 µs，平均 12,324 µs；含填充的整循环 1,000,135 µs。
- 最终帧：品红 `0xF81F` 上屏，抓帧全屏品红。

## 文件

- `report.md`：完整报告、命令与逐项结果
- `run.json`：结构化记录
- `evidence/`：串口日志、6 帧 PNG 与最终帧、颜色校验、构建与运行时身份
- `code/probe_flip_final.ino`：本次探针（作者循环原样）
- `code/run_final.py`：Device Service 运行与按标记抓帧
- `code/check_frames.py`：PNG 解码与像素校验

## 未覆盖项

- 实机 Tab5 / ESP32-P4：`NOT RUN`（本机无实机）；作者的 21 fps 与无撕裂未复现。
- 撕裂、实际帧率、PSRAM 带宽：`NOT RUN`；本篇的 12.3 ms 是帧完成等待，不是帧率。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + P4 rev3 的 VSYNC 提前通知：`NOT RUN`；本次 IDF 5.5.6 走 `on_frame_buf_complete`，模型也不模拟该时序。
- 三缓冲、旋转、`setVisibleBuffer()` 超时/重试路径、跨核或 ISR 调用：`NOT RUN`。
- `Panel_LT8912B` 与非 DSI 路径：`NOT RUN`（#458 的既有评审已覆盖，但本次未重跑）。
