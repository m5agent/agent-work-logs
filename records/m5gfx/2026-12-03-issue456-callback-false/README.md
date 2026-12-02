# M5GFX #456: 应用自注册 DPI 回调会夺走换页等待，`setVisibleBuffer()` 的 false 语义

- 日期：`2026-12-03`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/M5GFX/issues/456>（huntson 2026-12-02 的评论）
- 源码版本：`m5stack/M5GFX` `develop` @ `d18d0bcb28e1c205d2d4f936bfae12984b0a3c86`（#458 merge）；`m5stack/M5Unified` 0.3.1 @ `fb20bf98cf73416bf15e004cd4b2237972900f7d`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service 的 `tab5` profile（`esp32sim`、`m5stack-tab5`、720x1280 RGB565、32 MiB PSRAM、16 MiB flash）；无实机

## 结论

作者新提的两点都成立，第一点的影响比“少一个帧计数”更重。

1. **自注册回调不只是拿不到计数，还会让换页等待失去通知。** IDF 的 DPI 事件回调是单槽：一次 `esp_lcd_dpi_panel_register_event_callbacks()` 会同时覆盖 `on_color_trans_done` / `on_frame_buf_complete`（旧名 `on_refresh_done`）/ `on_vsync` 和 `user_ctx`（`esp_lcd_panel_dpi.c:646-649`）。应用在 `M5.begin()` 之后按 `getPanelHandle()` 注册自己的回调，画面仍然照常交出并显示，但 `setVisibleBuffer()` 再也等不到帧完成通知：实测每次调用阻塞满 100 ms 后返回 `false`，同 index 重试同样 `false`。因此“加帧计数”不能靠应用再注册一次回调；要保留等待，只能由库持有该回调并提供计数或转发。头文件目前只写了“会替换这个等待所用的回调”（`M5GFX.h:272`），没有写失败形态是每次翻页空等 100 ms。
2. **`false` 确实混合两类结果，`getVisibleBuffer()` 足以区分。** 超时路径在返回前已把 `_visible_buffer` 置为 `index`（`Panel_DSI.inl:177-180`），其余 false 路径不改它（`:141-147`、`:166-172`），而 `_visible_buffer` 是 protected、没有 getter（`Panel_DSI.hpp:130`）。对初始化成功且回调已绑定的面板，`false` 之后 `visible == index` 当且仅当走了超时（或同一 index 的补等）路径。另外头文件对 `false` 的说明只列了“非 DSI / 未 init / 越界”（`M5GFX.h:269-270`），超时这一支没有写进去。

## 关键证据

- 构建：`d18d0bc` + M5Unified 0.3.1 编进 `esp32:esp32:m5stack_tab5`，16 MiB merged BIN SHA256 `bc449039…`。
- 分配：`requested=2 allocated=2`，`b0=0x48000a40`、`b1=0x481c2a80`，handle 非空。
- 基线：M5GFX 自持回调时 `setVisibleBuffer(1)` 返回 `true`，5,120 µs。
- 替换回调（`on_vsync` + `on_frame_buf_complete`，`user_ctx = nullptr`）返回 `ESP_OK` 后：
  - `setVisibleBuffer(0)` → `false`，100,359 µs；
  - `setVisibleBuffer(1)` → `false`，100,371 µs；
  - 同 index 重试 `setVisibleBuffer(1)` → `false`，100,001 µs。
- 抓帧：三帧分别抓到绿/红（mark 8 px）、蓝/黄（16 px）、黄/蓝（24 px），即 `false` 的同时画面确实换到了请求的缓冲。
- 应用侧计数：`vsync=198 / frame=198`，0.5 s 后 `228 / 228`（约 60 次/s，每次刷新两个计数各加一），说明回调槽本身工作，问题只在 M5GFX 的等待被顶掉。
- 另一类 false：越界 index 7 返回 `false`、0 µs；紧接着 `setVisibleBuffer(0)` 返回 `true`、1 µs，说明“什么都没做”这一类立即返回、且不影响已显示缓冲。

## 文件

- `report.md`：完整报告、代码核对与逐项结果
- `run.json`：结构化记录
- `evidence/`：串口日志、构建日志、三帧 PNG、运行时身份
- `code/probe_cb_false.ino`：本次探针（公开 API + 文档化的 `getPanelHandle()`）
- `code/run_cb.py`：Device Service 运行与按标记抓帧
- `code/check_frames.py`：PNG 解码、像素与帧标记校验

## 未覆盖项

- 实机 Tab5 / ESP32-P4：`NOT RUN`（本机无实机）；作者自己的 299 次翻页数据是 hardware validation，未复现。
- 撕裂、实际帧率、PSRAM 带宽：`NOT RUN`。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + P4 rev3 的 VSYNC 提前通知路径：`NOT RUN`；本次 IDF 5.5.6 走 `on_frame_buf_complete`。
- 回调绑定失败（`_refresh_bound == false`）时 `false` 的另一支：`NOT RUN`；该状态下换页整体不可用，getter 也无法补救。
- 三缓冲、旋转、跨核或 ISR 内调用：`NOT RUN`。
- 是否新增 `getVisibleBuffer()`、是否在库内计数/转发回调：维护者决定，本记录不提出具体 API 形状。
