# M5GFX #456：`setDrawBuffer` 原型在 Tab5 虚拟设备上的验证

- 日期：`2026-12-01`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/M5GFX/issues/456>（huntson 的后续评论，承接 <https://github.com/m5stack/M5GFX/pull/457>）
- 源码版本：`m5stack/M5GFX` `develop` @ `95053731739d1bd5181a4bf98dda447b36293318`；`m5stack/M5Unified` 0.3.1 @ `fb20bf98cf73416bf15e004cd4b2237972900f7d`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service 的 `tab5` profile（`esp32sim`、`m5stack-tab5`、720x1280、32 MiB PSRAM、16 MiB flash）；无实机

## 结论

作者确认 #457 已覆盖本地补丁的「申请两块缓冲」和「拿到第二块缓冲 + `esp_lcd` handle」两部分，只剩「让 M5GFX 画进选定的缓冲」一件仍需本地重绑行表。为确认这个剩余接口在 Tab5 上确实可行，本次在 `develop` `9505373` 上做了一个**本地原型**（未合并、未推送上游）：给 `Panel_DSI` 增加 `setDrawBuffer(index)`，按选定物理缓冲重建 `_lines_buffer`，并让 `getBuffer()` 返回当前绘制目标。

在 Tab5 虚拟设备上的结果：切到 buffer 1 后，M5GFX 自己的 `fillScreen()` 写进 buffer 1、buffer 0 校验和不变；`esp_lcd_panel_draw_bitmap(..., buffer1)` 上屏为全绿。切回 buffer 0 后 `fillScreen()` 写进 buffer 0、buffer 1 不变，上屏全红。越界索引返回 false。即：**一个受支持的 `setDrawBuffer()` 足以让作者丢掉最后这段本地代码**，接口本身尚未进入 `develop`，是否加入仍由维护者决定。

## 关键证据

- 构建：`develop` `9505373` + M5Unified 0.3.1，FQBN `esp32:esp32:m5stack_tab5`；16 MiB merged BIN SHA256 `02d529b2d5d8966e5926d56d323a1d0662a684f160b691d3be1572c5fde62fae`。
- 运行：`esp32sim`，session `3335a4c48d5840188f08f0ac825305f1`，runtime commit `4f6d17deff0c635f9b07bdc2c718221bcde8a0d9`。
  - `allocated=2`，`draw=buffer0`；`fillScreen(0x001F)` 只改 buffer 0，buffer 1 全 0。
  - `setDrawBuffer(1)=true`，`getBuffer()==buffer1`；`fillScreen(0x07E0)` 后 buffer 1 首像素 `0x07e0`，buffer 0 校验和前后都是 `97686000`；上屏帧全绿。
  - `setDrawBuffer(0)=true`，`fillScreen(0xF800)` 后 buffer 0 首像素 `0xf800`，buffer 1 校验和前后都是 `1b8c0000`；上屏帧全红。
  - `setDrawBuffer(2)` 与 `setDrawBuffer(9)` 都返回 false，绘制目标仍为 buffer 0。
- 截帧：`frame_show_b1.png` 全 `(0,255,0)`，`frame_show_b0.png` 全 `(255,0,0)`，均 720x1280 / 921,600 像素。

## 文件

- `report.md`：完整报告、原型改动与命令
- `run.json`：结构化记录
- `evidence/`：串口日志、两帧 PNG、帧颜色统计
- `patches/0001-panel-dsi-setdrawbuffer-prototype.patch`：仅用于验证的本地原型 diff（不是提交给上游的补丁）
- `code/probe_setdraw.ino`：本次探针

## 未覆盖项

- 实机 Tab5：`NOT RUN`（本机无实机）。作者报告的 317 次翻页 / 最长 18.3 ms 是他们的实机测量，本次未复现。
- 翻页节奏、撕裂、带宽：未测量；只验证两次单帧切换。
- 三缓冲路径、旋转显示、写事务中途切换的防护：未执行（原型只在每次 `fillScreen()` 完成后切换）。
- `Panel_LT8912B`、IDF 6.x 运行时、CoreP4X / StamP4XHub：`NOT RUN`。
- 原型不是最终 API：命名、`getBuffer()` 是否应跟随绘制目标、板级默认范围都仍需维护者决定。
