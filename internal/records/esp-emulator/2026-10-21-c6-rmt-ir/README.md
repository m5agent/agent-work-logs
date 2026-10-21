# ESP-Emulator ESP32-C6 RMT 红外数据面闭环

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 源码版本：`esp-emulator @ 0db6dcc`
- 固件：UIFlow2 `v2.5.3`

## 结论

新增 ESP32-C6 RMT TX/RX 控制器模型，覆盖 APB FIFO、硬件符号 RAM、
`TX_END/RX_END` 中断和宿主符号抓取。NanoC6 与 Nesso N1 的官方
`hardware.IR.tx()` 均成功发送 NEC `0x56/0xA3`，捕获 34 个符号并解码一致。

## 关键证据

- NanoC6 控制台：boot/main 标记、板型 140、IR TX 标记
- Nesso N1 外设回归：`2 PASS / 0 FAIL`
- NEC 抓取：34 symbols，address `0x56`，command `0xA3`
- 外设目录：`ir-tx-c6` 已改为 simulated
- C6 QEMU patch 干净基线 `git apply --check` PASS

## 未覆盖项

- ESP32-C6 RMT RX 仍需实际设备测试；
- ESP32-C6 LEDC 蜂鸣器仍未闭环；
- 真机复测；
- Tab5 / CardputerZero 高带宽后端。
