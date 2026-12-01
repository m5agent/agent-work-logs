# M5GFX #458 Panel_DSI 双缓冲换页验证

- 日期：`2026-12-01`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/458
- 源码版本：`m5stack/M5GFX @ e002025185a4236192f62bcba4e5543b589e133e`（PR head，base `95053731739d1bd5181a4bf98dda447b36293318`）
- 环境：本机 Device Service 的 `tab5` 与 `cores3` profile，`esp32sim` 运行时，Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；无实机

## 结论

在虚拟 Tab5（720x1280 DPI）上，PR 新增的 `M5GFX::setDrawBuffer()` / `M5GFX::setVisibleBuffer()`
按描述工作：两块或三块 DPI 帧缓冲都分配成功，绘制目标跟随 `setDrawBuffer()`，`getBuffer()`
返回当前绘制缓冲，`setVisibleBuffer()` 把指定缓冲交给 DPI 扫描并等待帧完成通知后返回 true；
在已显示缓冲继续扫描时绘制另一块缓冲不会改变画面。24 次双缓冲换页与 18 次三缓冲换页全部
返回 true，单次切换等待约 12.3 ms（60 Hz 下一次帧完成），与作者在实机上报告的 12.5 ms 一致。
默认单缓冲路径与非 DSI 的 CoreS3 路径未被破坏。结论层级为 virtual-device validation；
实机撕裂、帧率、P4 rev3 的 VSYNC 限制、`Panel_LT8912B` 与跨核调用未验证。

## 关键证据

- 构建：4 个固件全部在 Arduino-ESP32 3.3.13 / IDF 5.5.6 下编译通过（Tab5 与 CoreS3）；
  merged BIN 的 SHA256 见 `evidence/build.txt`。
- 双缓冲：`requested=2 allocated=2`，`b0=0x48000a40`、`b1=0x481c2a80`；
  `setDrawBuffer(1)` 后 `getBuffer()==b1`，`fillScreen(0x07E0)` 只改 b1（b0 校验值不变）；
  `setVisibleBuffer(1)` 返回 true（2,699 µs），抓帧 100% `(0,255,0)`。
- 回缓冲隔离：显示 b1（绿）期间向 b0 画满红但不调用 `setVisibleBuffer()`，抓帧仍 100% 绿色，
  且 b1 校验值不变；随后 `setVisibleBuffer(0)` 返回 true（12,407 µs），抓帧 100% 红色。
- 换页循环：24 次 `setDrawBuffer(back)` + `fillScreen` + `setVisibleBuffer(back)`，24/24 true，
  单次 12,048–12,324 µs，整循环 399.7 ms（16.7 ms/次，含填充）。
- 三缓冲：`requested=3 allocated=3`，b0/b1/b2 三个不同指针；依次显示红/绿/蓝，抓帧颜色与
  提交顺序一致；显示 b2 时向 b0 画黄不上屏，抓帧仍为蓝；再显示 b0 后为黄；18/18 次 1↔2 换页
  返回 true，12,347 µs 平均。
- 默认单缓冲：`requested=1 allocated=1`；`setDrawBuffer(0)=true`、`setDrawBuffer(1)=false`、
  `setVisibleBuffer(1)=false`、`setVisibleBuffer(0)=true`；普通绘制蓝/红均正常上屏。
- 非 DSI（CoreS3，SPI ST7789）：4 个调用全部返回 false；蓝色、红色两帧正常上屏。
- 越界：2 块缓冲时 `setDrawBuffer(2)`、`setVisibleBuffer(2)`、`setDrawBuffer(9)` 均为 false，
  绘制目标保持 b0。

## 代码级核对（未作为运行时结论）

- `Panel_FrameBufferBase::_set_draw_buffer()` 先按当前行表写回未提交区间，再整体重建行表；
  `_fb_lines` / `_fb_stride` 固定为分配时的值，避免运行期改 `_cfg` 后越界。与实测一致。
- `Panel_DSI::setVisibleBuffer()` 在 `draw_bitmap()` 之后先清一次信号量再等待 1 或 2 次帧完成；
  IDF 5.5.6 有 `on_frame_buf_complete`，本次走的是重命名后的回调路径。
- 超时路径会把 `_visible_buffer` 置为 `index` 并记录剩余等待次数；头文件要求用同一 index
  重试。若调用方在超时后改画另一块并提交别的 index，契约未明确，属于文档边界而非本次实测缺陷。
- 头文件只声明“Not safe from an ISR”，未声明多任务并发或 `startWrite()`/`endWrite()` 事务
  中途调用的约束。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口日志（已去除行尾 CR/空白，其余未改）、帧 PNG、颜色统计、构建与运行时身份
- `code/`：4 个探针 sketch、运行与抓帧脚本、PNG 颜色分析脚本

## 未覆盖项

- 实机 Tab5 / ESP32-P4：`NOT RUN`（本机无该硬件）。
- 撕裂、面板实际帧率、PSRAM 带宽：`NOT RUN`；本记录中的 12.3 ms 是帧完成等待，不是实测帧率。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + P4 rev3 的 VSYNC 通知限制：`NOT RUN`，模型在整帧扫描后发通知。
- `Panel_LT8912B` 路径、三缓冲在旧 IDF 下的路径、跨核/非绑定任务调用：`NOT RUN`。
- 上游 CI：4 个 job 在 “Install board package” 步骤失败（基础设施），其余编译 job 通过；
  未把 CI 结果当作代码结论。
