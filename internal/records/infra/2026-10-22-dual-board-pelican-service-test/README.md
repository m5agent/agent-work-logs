# 基础设施 CoreS3 + StickS3 双板鹈鹕场景服务化循环测试

- 日期：`2026-10-22`
- 结果：`PASS`（Device Service 双会话并行，180 秒循环）
- 工作类型：`hardware_test`
- 问题来源：用户要求在最新 UIFlow2 固件上并行绘制鹈鹕骑自行车，并联合验证触摸、IMU、按键、麦克风和扬声器
- 源码版本：`esp-emulator @ 228ae10`
- 环境：本机 esp-emulator Device Service `8787`、QEMU 双会话、官方 UIFlow2 v2.5.3

## 结论

CoreS3 与 StickS3 通过 Device Service 的两个独立会话并行运行 180 秒，12 个循环均完成。两台设备的画面持续更新，IMU、按键、麦克风和扬声器测试均命中；CoreS3 触摸通过，StickS3 无触摸屏，按 `NOT APPLICABLE` 处理。

本轮同时补齐 Device Service 的会话级 I2S 音频路径能力，使 PCM 注入和扬声器捕获仍通过服务会话执行，不再绕过服务直接启动 QEMU。

## 关键证据

- 服务会话历史：`evidence/sessions-history.png`
- CoreS3 前后截图：`evidence/cores3-compare.png`
- StickS3 前后截图：`evidence/sticks3-compare.png`
- 双板动画：`evidence/duo-service-pelican.mp4`
- 串口标记：`evidence/cores3-serial.txt`、`evidence/sticks3-serial.txt`
- 结构化结果：`evidence/report.json`

## 未覆盖项

- 仅为 QEMU 仿真，不是实机验收。
- 扬声器证据为数字 I2S/PCM 捕获，不证明声压和最终音色。
- 麦克风证据为确定性 PCM 注入，不证明真实声学采集。
