# ESP-Emulator 跨设备 IR / 摄像头 / RGB 补测

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`（仿真回归）
- 源码版本：`esp-emulator @ d7c040c`
- 固件：UIFlow2 `v2.5.3`

## 结论

补齐了之前只登记、未逐设备验收的路径：

- AtomS3R、Cardputer-ADV、PaperColor 的 RMT NEC 红外发送；
- StackChan GC0308 / LCD_CAM / GDMA 摄像头快照与显示；
- PaperMono 通过 M5PM1 + M5IOE1 实现的 RGB 控制。

新增用例合计 `5 PASS / 0 FAIL`，外设矩阵总数更新为 53。

## 关键证据

- AtomS3R IR：NEC `0x56 / 0xA3` RMT 解码 PASS
- Cardputer-ADV IR：NEC `0x56 / 0xA3` RMT 解码 PASS
- PaperColor IR：NEC `0x56 / 0xA3` RMT 解码 PASS
- StackChan camera：320×240 RGB565 快照并显示
- PaperMono RGB：`r=0 g=1 b=0 pwm=4080`

## 未覆盖项

- 真机复测；
- NanoC6 的 C6 RMT 红外与 RGB；
- Nesso N1 蜂鸣器和红外；
- Tab5 P4 高带宽外设；
- CardputerZero Linux 后端。
