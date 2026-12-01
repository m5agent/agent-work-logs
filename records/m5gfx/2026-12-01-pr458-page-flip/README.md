# M5GFX #458 Panel_DSI 双缓冲换页验证

- 日期：`2026-12-01`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/458
- 源码版本：`m5stack/M5GFX @ e002025185a4236192f62bcba4e5543b589e133e`（PR head，base `95053731739d1bd5181a4bf98dda447b36293318`）
- 环境：本机 Device Service 的 `tab5` / `cores3` profile，`esp32sim` 运行时，Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；无实机

## 结论

PR 新增的 `setDrawBuffer()` / `setVisibleBuffer()` 在虚拟 Tab5 上按描述工作：2 块和 3 块 DPI
帧缓冲都能分配，绘制目标与 `getBuffer()` 跟随切换，`setVisibleBuffer()` 会切换 DPI 扫描并在
帧完成后返回 true；显示一块缓冲时绘制另一块不会改变画面。24 次双缓冲换页和 18 次三缓冲换页
全部返回 true，单次切换等待约 12.3 ms，与作者实机报告的 12.5 ms 一致。默认单缓冲与 CoreS3
（非 DSI）路径未受影响。证据层级为 virtual-device validation；实机、撕裂、P4 rev3 限制和
`Panel_LT8912B` 未验证。

## 关键证据

- 构建或运行：Arduino-ESP32 3.3.13 / IDF 5.5.6 下 4 个固件全部编译通过；merged BIN SHA256
  见 `evidence/build.txt`。
- 产物或部署：2 缓冲 `b1-b0=0x1C2040`，3 缓冲第三个指针独立；越界索引均返回 false。
- 实机或服务执行：无实机；在 `esp32sim` 的 Tab5 profile 上执行，抓帧经 Device Service 的
  `frame.png` 导出。
- 日志、测量或协议：换页循环 24/24 true、12,048–12,324 µs/次；后台缓冲绘制不上屏；
  单缓冲与 CoreS3 路径正常。详见 `evidence/serial-*.txt` 与 `evidence/frame-colors.txt`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口日志、帧 PNG、颜色统计、构建与运行时身份
- `code/`：探针 sketch、抓帧/时间线脚本、PNG 颜色分析脚本

## 未覆盖项

- 实机 Tab5 / ESP32-P4：`NOT RUN`。
- 撕裂、实际帧率与带宽：`NOT RUN`。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + P4 rev3 的 VSYNC 通知限制：`NOT RUN`。
- `Panel_LT8912B`、跨核调用、旧 IDF 三缓冲路径：`NOT RUN`。
