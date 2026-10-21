# ESP-Emulator 外设控制器与数据面闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求所有现有和未来主控都完整模拟显示/触摸之外的 IMU、音频、摄像头、电源、RTC、继电器、总线等外设
- 源码版本：
  - `esp-emulator @ 560d406`
  - follow-up：`esp-emulator @ 07d2b62`
  - NFC follow-up：`esp-emulator @ 2f401a5`
  - body follow-up：`esp-emulator @ 43e72d8`
  - actuator follow-up：`esp-emulator @ 2ea62f5`
  - `M5StopWatch-QEMU/build/qemu @ da100c9` + 既有板级补丁 + 本记录增量补丁
  - UIFlow2 `v2.5.3`

## 结论

本轮把外设仿真从“芯片身份识别”推进到可注入、可回读、可自动断言的控制器和
总线级闭环：

- BMI270 在 StickS3、AtomS3R、CoreS3、StopWatch 上完成配置上传、使能和
  accel/gyro 数据读取；
- BMM150 经 Sensor Hub 完成磁力计数据闭环；
- INA226 完成校准值、总线电压、电流、功率和 ID 寄存器语义；
- CoreS3 GC0308 通过 ESP32-S3 LCD_CAM、GDMA RX 描述符、VSYNC/半缓冲事件完成
  `camera.snapshot()` 和屏幕显示；
- StopWatch 完成 M5PM1、RX8130、CST820、BMI270 和按键闭环；
- StamPLC 完成 PI4IOE、RGB 和 INA226 闭环。
- PaperMono 完成 SSD1677、FT6336、用户按键和 DWC SDMMC 块读写闭环；
- StickS3 完成 UIFlow2 `hardware.IR` 的 RMT/NEC 发送与接收闭环。
- PaperMono 和 StackChan 完成 ST25R3916 I2C NFC 标签检测、读页和写页回读。
- StackChan 完成 Si12T 三点身体触摸和 M5IOE1 12 路 RGB 数据面。
- StopWatch 完成 M5IOE1 PWM1 振动马达开关与占空比回读。

外设矩阵为 `13 PASS / 1 PARTIAL`；CoreS3 LTR553 的 `M5.Als` 仍返回 0。
全量 UIFlow2 设备矩阵为 `13 PASS / 1 EXCLUDED / 0 FAIL`。总体仍为 `PARTIAL`，
因为音频 PCM、USB Host、LoRa/NFC 包级协议和部分新主控高带宽外设尚未闭环，
且所有结果均为仿真，不是实机验收。

## 关键证据

- 外设矩阵：`{"PARTIAL": 1, "PASS": 13}`
- 全量矩阵：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`
- StickS3：acc/gyro `0.25 -0.50 0.75 / 10 -20 30`
- AtomS3R：acc/gyro `-0.50 -0.25 0.75 / -20 -10 30`，
  mag `-30 -19.5 -90`
- CoreS3 camera：`snapshot ok 320x240 153600 bytes`，屏幕显示 RGB565 测试图样
- StamPLC INA226：`12.00 V / 0.500 A`
- StopWatch RTC：`2026-10-21 02:12:34`
- PaperMono：`sd: rw ok`，SD 块 100 写入后同块回读
- StickS3 IR TX：34 个 NEC 符号解码为 `address=0x56 / command=0xA3`
- StickS3 IR RX：UIFlow2 回调收到 `address=0x56 / data=0xA3`，UI 成功标记
- PaperMono NFC：UID `DEADBEEF`，page 8 写 `TEST` 后回读一致
- StackChan NFC：同一 UID，page 12 写 `CHAN` 后回读一致
- StackChan Si12T：touch-bits `2` 解码为 `[2, 0, 0]`
- StackChan RGB：12 路 LED RAM 读回 RGB565 `0xF800`
- StopWatch vibration：on duty `2055`，off enable bit `0`
- Patch 对声明基线 `git apply --check`：PASS
- 公共仓库测试与设备矩阵：PASS

## 文件

- `report.md`：实现、根因、执行、验证边界与后续工作
- `run.json`：结构化记录
- `evidence/`：六台设备的最终屏幕证据
- `evidence/followup-2026-10-21-ir-sd-rmt/`：PaperMono SD、IR TX/RX、I2C NFC 和最终矩阵证据
- `patches/`：QEMU 外设模型与数据面增量补丁

## 未覆盖项

- 音频 I2S/PDM PCM 注入和捕获；
- ESP32-C6 RMT/IR 路径；
- SX1262 LoRa、ST25R3916 SPI/NFCCap 路径；
- Cardputer/PaperColor SPI SD、USB Host 虚拟端点；
- Tab5 SC2356/MIPI-CSI、ES8388 和 ST7123 完整数据面；
- 所有目标型号的真机复测。
