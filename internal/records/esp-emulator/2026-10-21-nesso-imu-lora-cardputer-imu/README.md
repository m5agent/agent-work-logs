# ESP-Emulator Nesso IMU/LoRa 与 Cardputer IMU 数据面

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 源码版本：`esp-emulator @ 38a647e`
- 固件：UIFlow2 `v2.5.3`

## 结论

本轮把 Nesso N1 的 BMI270 从仅返回芯片 ID 补齐为可用 IMU 数据面，并新增
Cardputer-ADV BMI270 独立闭环。Nesso 的 SX1262 现在通过共享 SPI 引脚、
GPIO23 片选和芯片命令/FIFO 模型完成 `M5LORA` 发送与回读。

完整矩阵结果：

```text
外设：57 PASS / 0 FAIL
设备：13 PASS / 1 EXCLUDED / 0 FAIL
```

## 关键证据

- Nesso BMI270：QOM 注入 `0.25/-0.50/0.75 g`、`10/-20/30 dps` 后 UIFlow2
  `Imu` API 返回一致值；
- Cardputer-ADV BMI270：同一寄存器路径在 I2C `0x69` 闭环；
- Nesso SX1262：`868 MHz / SF7 / 125 kHz`，发送并回读 `M5LORA`；
- C6 SPI2 增加 DMA `TRANS_DONE` 状态，LoRa 位流经过 GPIO20-23；
- C6 QEMU patch 对 base `febae18` 执行 `git apply --check` PASS；
- 外设目录仍为 `56 models / 48 simulated / 8 planned`。

## 未覆盖项

- Nesso GPIO11 I2S 1-bit ΔΣ 蜂鸣器仍未闭环：`Speaker.begin()` 与 I2S/GDMA
  启动可见，但捕获缓冲仍全零；
- ST25R3916 SPI/NFCCap、USB Host、Tab5 SC2356/ES8388/ST7123 和
  CardputerZero Linux 后端仍未完成；
- 所有结论均为仿真验收，真机测试 `NOT RUN`。

## 导航

- `report.md`：实现、根因、验证命令和边界
- `run.json`：机器可读记录
- `evidence/`：脱敏矩阵摘要、屏幕截图和 patch SHA256
- `patches/`：本轮 C6 QEMU 补丁快照
