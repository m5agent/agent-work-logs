# StickS3/CoreS3 UIFlow2 外设 API 探测

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求以 StickS3 和 CoreS3 为例，验证 UIFlow2 的 IMU、按键、摄像头等外设接口
- 源码版本：
  - `esp-emulator @ 52bc47c`
  - `M5StopWatch-QEMU/build/qemu @ da100c9` + 项目既有板级补丁 + 本记录外设补丁
  - UIFlow2 `v2.5.3`

## 结论

本轮得到的是按 API 拆分的真实仿真结果，不是一个笼统 PASS：

- StickS3：A/B/P 按键、M5PM1 电源 telemetry 通过；BMI270 可识别并启用，
  但 accel/gyro 数值仍为全零。
- CoreS3：触摸、PWR、AXP2101 电源 telemetry、PCF8563 RTC 通过；
  BMI270 数值仍为全零，BMM150 磁力计返回不可信全零。
- CoreS3 摄像头：`camera.init(RGB565, QVGA)` 通过 GC0308 SCCB 初始化；
  `camera.snapshot()` 返回 `None`，因为 QEMU 尚未实现 ESP32-S3
  LCD_CAM capture/DMA。

因此总结果为 `PARTIAL`。所有结论均为仿真，不是实机 PASS。

## 关键证据

- StickS3：`A:1 B:1 P:1`，`bat:87% 4000mV c:1`，BMI270 type `6`、
  enabled `1`，acc/gyro 为 `0`。
- CoreS3：`PWR:1 touch:1`，`bat:87% 4000mV c:1`，RTC 输出有效日期时间；
  BMI270 type `6`，acc/gyro/mag 仍为 `0`。
- CoreS3 摄像头：屏幕明确显示 `camera partial / init ok; snapshot returned None`。
- StickS3/CoreS3 原 UI 矩阵回归：`2 PASS / 0 FAIL`。
- 公共仓库 CI：PASS。

## 文件

- `report.md`：实现、问题、执行、API 矩阵、边界和后续工作
- `run.json`：结构化记录
- `evidence/`：脱敏矩阵、StickS3/CoreS3 外设截图、摄像头初始化截图
- `patches/`：QEMU 按键、AXP2101 电源、PCF8563 和 GC0308 增量补丁

## 未覆盖项

- 真机复测。
- BMI270 加速度计/陀螺仪实时数据。
- BMM150 磁力计数据。
- CoreS3 LCD_CAM 摄像头帧。
- StickS3 IR 和音频数据链路。
