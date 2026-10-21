# ESP-Emulator 共享 SPI NFC 与 CC1101 Cap 数据面

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 源码版本：`esp-emulator @ 5209837`
- 固件：UIFlow2 `v2.5.3`

## 结论

Cardputer-ADV 的 SPI2 现在支持按 CS 动态复用多个从设备。同一总线上：

- microSD：CS `G12`；
- ST25R3916 NFC Cap：CS `G6`；
- CC1101 Sub-GHz Cap：CS `G5`；
- BMI270 同时保持 I2C `0x69` 闭环。

ST25R3916 SPI 完成 UID `DEADBEEF`、page4 `M5N1`、page8 写入/回读
`TEST`；CC1101 完成 868 MHz 配置、`M5CC1101` 发送和芯片 FIFO 回读。

完整矩阵：

```text
外设：59 PASS / 0 FAIL
设备：13 PASS / 1 EXCLUDED / 0 FAIL
```

## 关键证据

- 同一轮 Cardputer-ADV SD/IMU/NFC/CC1101：`4 PASS`；
- ST25R3916 NFCCap SPI 页面读写 PASS；
- CC1101 Cap 本地 TX/RX 回环 PASS；
- QEMU S3 full snapshot patch 对 `da100c9` 的 `git apply --check` PASS；
- 外设目录：`57 models / 50 simulated / 7 planned`。

## 未覆盖项

- Nesso GPIO11 I2S 1-bit ΔΣ 蜂鸣器仍为 planned；
- USB Host、Tab5 MIPI-CSI/ES8388 和 CardputerZero Linux 后端仍未完成；
- 所有结论均为仿真验收，真机测试 `NOT RUN`。

## 导航

- `report.md`：实现、验证和边界
- `run.json`：机器可读记录
- `evidence/`：脱敏矩阵摘要、截图和 patch SHA256
- `patches/`：S3 QEMU 完整快照补丁
