# MotoNav 真机 UI 与模拟器黑屏差异（更正记录）

- 日期：`2026-10-22`
- 结果：`PARTIAL`（真机 UI PASS；模拟器黑屏未定位）
- 工作类型：`service_debug`
- 对象：MotoNav v7.12.3，StopWatch
- 更正前记录：`2026-10-22-motonav-stopwatch-hardware`

## 更正

之前把真机摄像头画面判断成了 assert/backtrace，这是错误的。旋转和裁剪后可以清楚看到：

**真机显示的是 MotoNav UI，不是崩溃文本。**

真机串口仍有 `nvs_open failed`，但应用 UI 实际渲染出来了，因此该日志在该路径下不是致命错误。

## 当前差异

| 环境 | 结果 |
| --- | --- |
| 真机 StopWatch | MotoNav UI 可见；完整功能未逐项验收 |
| 模拟器 StopWatch | 711 B 黑帧；串口持续 `nvs_open failed` → assert → core dump → reboot |
| 模拟器 reference StopWatch | 正常出帧，说明 StopWatch 显示链路整体可用 |

## 结论

模拟器黑屏**不是**因为 MotoNav 没有画面，也不是因为 StopWatch 模拟器完全不可用。它说明 MotoNav 在模拟器环境中走到了与真机不同的启动/初始化路径。

当前能确定：

- 真机：UI 启动成功；
- 模拟器：进入 assert/reboot 循环，未进入首帧；
- 具体 assert 地址 `0x42047c4f` 需要固件 ELF/MAP 才能符号化定位；
- 可能涉及 NVS 初始化、StopWatch 板级模型、PSRAM/电源或某个外设驱动差异。

## 证据

- `evidence/camera-motonav-ui.jpg`：真机原始摄像头图
- `evidence/camera-ui-rotated.png`：旋转/放大后的 MotoNav UI
- `evidence/real-hardware-serial.json`：真机串口
- `evidence/simulator-serial.json`：模拟器崩溃循环串口
- `evidence/simulator-frame.png`：模拟器 711 B 黑帧
- `evidence/summary.json`
