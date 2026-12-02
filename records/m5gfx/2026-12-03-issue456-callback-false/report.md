# M5GFX #456 后续：DPI 回调替换与 `setVisibleBuffer()` 的 false 语义

- 日期：`2026-12-03`
- 结果：`PARTIAL`（virtual-device validation 通过；实机未验证）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/M5GFX/issues/456>（huntson 2026-12-02 评论）
- 源码版本：`m5stack/M5GFX` `develop` @ `d18d0bcb28e1c205d2d4f936bfae12984b0a3c86`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service `tab5` profile（`esp32sim`，720x1280 RGB565，32 MiB PSRAM，16 MiB flash）；无实机

## 1. 问题与目标

作者在确认 #458 已覆盖页翻转后，补了两条“不影响翻页”的观察：

1. M5GFX 持有 DPI 回调后，应用无法再统计帧/vsync；应用自己的 `esp_lcd_dpi_panel_register_event_callbacks()` 会替换 M5GFX 的整组回调与 `user_ctx`（作者引 `Panel_DSI.inl:100`）。他此前用 `on_vsync` 做“有多少次刷新正好撞上拷入显示缓冲”的诊断，希望有帧计数或从 `dpi_on_refresh_done()`（`:64`）链式转发的办法。
2. `setVisibleBuffer()` 返回 `false` 可能是“超时且 index 已成为显示缓冲”（`:177-179`），也可能是“什么都没做”（越界、无回调、`draw_bitmap()` 失败；`:141-146`、`:166-171`）；`_visible_buffer` 没有 getter（`Panel_DSI.hpp:130`），调用方无法判断。希望有 `getVisibleBuffer()`。

本次只用公开 API 与文档化的 `getPanelHandle()`，在 `d18d0bc` 上复验这两点，并区分哪些分支被实测、哪些只是代码核对。

## 2. 代码核对

- `Panel_DSI.inl:100` 是 `esp_lcd_dpi_panel_register_event_callbacks()`；IDF 5.5.6 的实现把三个回调字段与 `user_ctx` 一次性覆盖（`components/esp_lcd/dsi/esp_lcd_panel_dpi.c:646-649`），没有链式转发入口。作者的引用准确。
- M5GFX 在 `Panel_DSI::init()` 里只在 `getBufferCount() >= 2` 时绑定回调（`Panel_DSI.inl:359-361`）；等待用的信号量在 `dpi_refresh_ctx_t` 里，由 `dpi_on_refresh_done()`（`:64`）释放。
- `dpi_set_visible_buffer()`（`:137-183`）的 false 分支：
  - `:141-143` 缓冲数 0 / handle 空 / index 越界 —— 不改 `visible`；
  - `:145-147` 缓冲指针空 —— 不改 `visible`；
  - `:150-153` 同一 index 的补等再次超时 —— 不改 `visible`（此时它已等于 index）；
  - `:166-168` 没有信号量（回调未绑定）—— 不改 `visible`；
  - `:170-172` `esp_lcd_panel_draw_bitmap()` 失败 —— 不改 `visible`，且只有 `index != visible` 才可能走到这里（`:163-164` 先返回 true）；
  - `:177-180` 等待超时 —— **先 `visible = index` 再返回 false**。
- 因此对初始化成功、回调已绑定的面板：`false` 之后 `visible == index` ⇔ 超时/补等路径；`visible != index` ⇔ 什么都没做。一个 `getVisibleBuffer()` 足以区分，不需要额外的 out 参数。
- `_visible_buffer` 是 protected（`Panel_DSI.hpp:130`），`getBuffer()` 返回的是 `_frame_buffers[index]`（`Panel_DSI.hpp:68`），不反映显示缓冲，应用侧无法旁路推断。
- `M5GFX.h:269-270` 对 `setVisibleBuffer()` 的 false 说明只列了“非检测到的 DSI 面板 / 未成功 init / index 越界”，没有提超时；`:272` 已写明“`esp_lcd_dpi_panel_register_event_callbacks` 会替换这个等待所用的回调”，但没有写替换后的失败形态。

## 3. 构建与运行

```
arduino-cli compile --fqbn esp32:esp32:m5stack_tab5 --libraries ./libs \
  --build-path ./build_cb --output-dir ./out_cb ./probe_cb_false
```

M5GFX = `develop` `d18d0bc`；M5Unified = 0.3.1 `fb20bf9`；Arduino-ESP32 3.3.13 / IDF 5.5.6。sketch 552,180 B，merged BIN 16 MiB，SHA256 `bc449039085820e2529067ce6fa9139f0035a317163a2c24833ef85facc52d1c`。

探针顺序：

1. `setBufferCount(2)` 于 `M5.begin()` 前；记录 `allocated`、两个缓冲地址与 handle。
2. `A_RANGE`：`setVisibleBuffer(7)`（越界）计时；`A_ALREADY`：`setVisibleBuffer(0)`（已是显示缓冲）计时。
3. `B_NORMAL`：`setDrawBuffer(1)`、画绿底红块、`setVisibleBuffer(1)` 计时；抓帧。
4. `C_REGISTER`：按 `getPanelHandle()` 注册 `on_vsync` + `on_frame_buf_complete`（`user_ctx = nullptr`，两个回调都在 IRAM），返回 `ESP_OK`。
5. `C_FLIP0`：`setDrawBuffer(0)`、画蓝底黄块、`setVisibleBuffer(0)` 计时；抓帧。
6. `C_FLIP1`：`setDrawBuffer(1)`、画黄底蓝块、`setVisibleBuffer(1)` 计时；抓帧。
7. `C_RETRY`：按头文件要求用同一 index 重试计时；随后打印两个回调计数。

抓帧由 `code/run_cb.py` 在串口标记处向 Device Service 取 `frame.png`；`code/check_frames.py` 解码后同时校验角点背景色、中心矩形色与左上角白色帧标记（第 i 帧 8×i px，用来证明三帧不是同一张图）。

## 4. 结果

| 检查 | 结果 | 证据 |
| --- | --- | --- |
| `setBufferCount(2)` 生效 | PASS | `requested=2 allocated=2`，`b0=0x48000a40`、`b1=0x481c2a80`，handle 非空 |
| M5GFX 自持回调时换页 | PASS | `B_NORMAL ok=1 us=5120` |
| 越界 false 立即返回 | PASS | `A_RANGE ok=0 us=0`，随后的 `A_ALREADY ok=1 us=1` |
| 应用注册回调成功 | PASS | `C_REGISTER err=0` |
| 替换后 `setVisibleBuffer` 返回 false 且等满 100 ms | PASS | `100359` / `100371` / `100001` µs，均 `ok=0` |
| 返回 false 的同时画面仍切换 | PASS | 三帧角点/中心/标记全匹配：绿红 8 px、蓝黄 16 px、黄蓝 24 px |
| 应用侧回调确实在跑 | PASS | `vsync=198 / frame=198`，0.5 s 后 `228 / 228`（约 60 次/s） |
| 超时返回前已记录 `_visible_buffer = index` | REVIEW（代码） | `Panel_DSI.inl:177-180`；无 getter，运行时不可直接读 |
| 头文件 false 说明缺超时一支 | REVIEW（代码） | `M5GFX.h:269-270` vs `Panel_DSI.inl:177-180` |

结论分两层：

- **virtual-device validation**：回调替换导致每次 `setVisibleBuffer()` 空等 100 ms 并返回 false，而缓冲仍在 `draw_bitmap()` 中交出、画面照常显示；这是实测。
- **code-level verification**：false 的两类如何由 `_visible_buffer` 的状态区分、以及能否只靠 `getVisibleBuffer()` 补足。设备上无法直接读 protected 成员，故这一层不从运行时断言。

## 5. 影响与建议

- 应用若为了帧计数而自行注册回调，会静默失去翻页等待：每次翻页多 100 ms 且拿到 false，容易误判为换页失败并触发重试风暴。建议至少把这一失败形态写进 `M5GFX.h` 的 `setVisibleBuffer()` 注释。
- 帧计数/链式转发需要库持有唯一回调；`dpi_refresh_ctx_t` 已在每帧 ISR 里执行（`Panel_DSI.inl:64-74`），在其中累加计数成本很低，而把应用回调放进 ISR 链需要额外的是否可重入约定。具体形状由维护者决定。
- `getVisibleBuffer()` 对初始化成功的面板足够区分两类 false；同时应把头文件里 false 的列举补上超时一支。

## 6. 未覆盖项与风险

- 实机 Tab5 / ESP32-P4：`NOT RUN`，本机无实机；作者 299 次翻页、最长 18.0 ms 的数据未复现。
- 撕裂、实际帧率、PSRAM 带宽：`NOT RUN`；本文的 100 ms 是等待超时预算，不是帧率。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + P4 rev3 的 VSYNC 提前通知：`NOT RUN`，本次 5.5.6 走 `on_frame_buf_complete`。
- 回调绑定失败（`_refresh_bound == false`）：`NOT RUN`；该状态下 false 的另一支无法用 getter 区分，换页整体不可用。
- 三缓冲、旋转、跨核或 ISR 内调用：`NOT RUN`。
- 回滚方式：本记录只读，无上游改动；探针固件仅存在于本机测试会话与归档产物中。
