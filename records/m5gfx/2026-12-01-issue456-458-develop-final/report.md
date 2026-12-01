# M5GFX #456: PR #458 on `develop` replaces the last Tab5 page-flip patch

- 日期：`2026-12-01`
- 结果：`PARTIAL`（virtual-device validation 通过；实机与撕裂未验证）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/M5GFX/issues/456>（ainyan03 的评论）
- 关联 PR：<https://github.com/m5stack/M5GFX/pull/458>（merged）
- 源码版本：`m5stack/M5GFX` `develop` @ `d18d0bcb28e1c205d2d4f936bfae12984b0a3c86`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service `tab5` profile（`esp32sim`，720x1280 RGB565，32 MiB PSRAM，16 MiB flash）；无实机

## 1. 问题与目标

#456 的 Tab5 应用原来靠三处本地改动做页翻转：重指面板 `_lines_buffer` 让 M5GFX 画后台缓冲、直接取 `esp_lcd` panel handle、自行调用 `esp_lcd_panel_draw_bitmap()`。#457 解决了「申请两块缓冲 + 取缓冲/handle」；#458 增加 `setDrawBuffer()` / `setVisibleBuffer()`，作者因此请 m5agent 在 `develop` 上实测，确认最后的重指补丁和直接 DPI 调用是否都能删掉。本次只回答这个问题。

## 2. 代码核对

- `M5GFX::setDrawBuffer()` / `setVisibleBuffer()` 声明在 `src/M5GFX.h:268` / `:275`，实现在 `src/M5GFX.cpp:1321` / `:1332`；仅对检测到的 `Panel_DSI` 生效，否则返回 false。
- `setBufferCount()` 在 `M5.begin()` 前的值由 `M5GFX::_init_adopted_panel()` 写入 `config_detail.fb_num`（`src/M5GFX.cpp:1068`）。
- `Panel_DSI` 把两个虚函数接到 `_set_draw_buffer()` 与 `Panel_DSI::setVisibleBuffer()`（`Panel_DSI.hpp:75-76`）；`_set_draw_buffer()` 先写回待提交区间，再按新缓冲重建行表（`Panel_FrameBufferBase.inl:107-123`）。
- `setVisibleBuffer()` 走 `dpi_set_visible_buffer()`（`Panel_DSI.inl:137-183`、`:366-371`）：未显示过时调用 `esp_lcd_panel_draw_bitmap()` 交出新缓冲，再按核绑定情况等 1 或 2 次帧完成通知；超时保留剩余次数，要求同一 index 重试。等待预算 100 ms（`dpi_take_notices`，`Panel_DSI.inl:120-127`）。
- IDF 5.5.6 有 `on_frame_buf_complete`（`Panel_DSI.inl:45`），本次运行走整帧完成通知，而不是 5.5.0–5.5.4 的 VSYNC 提前通知。
- PR head `e002025...` 与合并提交 `d18d0bc...` 的 GitHub compare 为 ahead 1、无文件变更，合并树与评审树一致。

## 3. 构建与运行

构建：

```
arduino-cli compile --fqbn esp32:esp32:m5stack_tab5 --libraries ./libs \
  --build-path ./build --output-dir ./out ./probe_flip_final
```

M5GFX = `develop` `d18d0bc`；M5Unified = 0.3.1 `fb20bf9`（与 tag tarball `diff -rq` 无差异）；Arduino-ESP32 3.3.13 / IDF 5.5.6。merged BIN 16 MiB，SHA256 `5ec56e500d2fd91a0bcadf86b8c55ad47bd245df7baade445c1cf6ef0545f46f`。

探针 `code/probe_flip_final.ino` 把作者循环按原样执行：

```cpp
M5.Display.setBufferCount(2);   // before M5.begin()
M5.begin();
size_t back = 1;
for (;;) {
  M5.Display.setDrawBuffer(back);
  // draw as usual
  if (M5.Display.setVisibleBuffer(back)) { back ^= 1; }
}
```

只用公开 API；没有访问 `_lines_buffer`，没有直接调用 `esp_lcd_panel_draw_bitmap()`（`getPanelHandle()` 只做非空检查）。

运行：本机 Device Service `tab5` profile，`runtime=esp32sim`，session `be0d3d92e97d43ce9c484992cb581e02`。脚本 `code/run_final.py` 在串口标记处抓 `frame.png`；`code/check_frames.py` 解码并检查角点与中心像素。`evidence/serial.txt` 开头的 ROM 启动行被两路 console 交错重复，探针输出的各行未改动。

## 4. 结果

| 检查 | 结果 | 证据 |
| --- | --- | --- |
| `setBufferCount(2)` 生效 | PASS | `requested=2 allocated=2`，`b0=0x48000a40`、`b1=0x481c2a80`，handle 非空 |
| 6 轮循环 `setDrawBuffer` | PASS | 6/6 true，且 `getBuffer()==getBuffer(back)` |
| 绘制落在后台缓冲 | PASS | 每轮被绘制缓冲校验值改变，另一块整轮前后不变 |
| `setVisibleBuffer` | PASS | 6/6 true，5,315–11,293 µs |
| 抓帧内容 | PASS | 6 帧角点/中心像素分别等于该轮背景/矩形色，6/6 |
| 紧循环 60 次换页 | PASS | 60 true / 0 false；12,321–12,403 µs；含填充 1,000,135 µs |
| 最终帧 | PASS | 品红 `0xF81F`，抓帧全屏 (255,0,255) |
| 实机撕裂/帧率 | NOT RUN | 本机无 Tab5 |
| VSYNC 提前通知路径 | NOT RUN | 运行在 IDF 5.5.6，模型不模拟 rev3 VSYNC |

串口关键行：

```
BEGIN requested=2 allocated=2 b0=0x48000a40 b1=0x481c2a80 handle=0x4ff3e540
ITER i=0 back=1 setDraw=1 getBufferIsBack=1 setVisible=1 us=5315 drawn=1b8c0000 other=00000000 other_before=00000000 other_after=00000000
...
ITER i=5 back=0 setDraw=1 getBufferIsBack=1 setVisible=1 us=11120 drawn=da686000 other=b2f46000 other_before=b2f46000 other_after=b2f46000
FLIPS n=60 ok=60 fail=0 us_min=12321 us_max=12403 us_avg=12324 total_us=1000135
FINAL back=1 shown=1 us=12270 b0=ed0c0000 b1=da686000
PROBE_DONE
```

`setVisibleBuffer` 的 12.3 ms 是一次帧完成等待，不是帧率。紧循环 16.7 ms/次包含整屏填充，不能当作实机 fps。

## 5. 对外回复要点

- 结论：在合并后的 `develop` 上，作者循环原样工作；重指 `_lines_buffer` 和直接 `esp_lcd_panel_draw_bitmap()` 两处都可以删。
- 证据等级：virtual-device validation（Tab5 esp32sim，720x1280，32 MiB PSRAM，IDF 5.5.6）。
- 必要步骤：`setBufferCount(2)` 仍在 `M5.begin()` 前；只用 `setVisibleBuffer()` 上屏；false 时用同一 index 重试。
- 未覆盖：实机、撕裂/帧率、P4 rev3 VSYNC 路径、三缓冲、超时重试、跨核。

## 6. 未覆盖项与风险

- 实机 Tab5：`NOT RUN`。作者报告的 21 fps、无撕裂无法在本机复现。
- 撕裂、实际帧率、PSRAM 带宽：`NOT RUN`。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 且 P4 rev3+ 的 VSYNC 提前通知：`NOT RUN`；本次 IDF 5.5.6 不在该区间。
- `setVisibleBuffer()` 的 100 ms 超时后重试路径：`NOT RUN`；探针所有调用都一次成功。
- 三缓冲、旋转、`startWrite()`/`endWrite()` 中途切换、跨核/ISR 调用：`NOT RUN`。
- `Panel_LT8912B` 与非 DSI 路径：`NOT RUN`；#458 评审时已做 CoreS3 与三缓冲回归，本次未重跑。

## 7. 回滚

本次不修改任何源码；探针与记录都在本仓库和本地构建目录，删除 `records/m5gfx/2026-12-01-issue456-458-develop-final/` 即可撤销记录。上游仓库未 push、未改动。
