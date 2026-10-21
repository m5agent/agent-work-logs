# ESP-Emulator 53 项外设矩阵与剩余设备契约

- 日期：`2026-10-21`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`（仿真回归）
- 源码版本：`esp-emulator @ 0128afd`
- 固件：UIFlow2 `v2.5.3`

## 结论

最终外设矩阵为 `53 PASS / 0 FAIL`，设备矩阵为
`13 PASS / 1 EXCLUDED / 0 FAIL`。

CardputerZero 和 Nesso N1 未完成的外设不再以空白或隐藏方式处理，已逐器件
登记为 planned：

- CardputerZero：ES8389、IMX219、SR9900A 以太网、USB Host；
- Nesso N1：ESP32-C6 RMT 红外和 GPIO11 蜂鸣器；
- 其他：Tab5 ES8388、SC2356、ST25R3916 SPI/NFCCap、通用 USB Host。

## 关键证据

- 外设矩阵：53/53 PASS
- 设备矩阵：13 PASS，CardputerZero EXCLUDED
- 外设目录：56 个模型，47 simulated / 0 partial / 9 planned
- 当前设备已使用的 I2C/SPI/UART/I2S/RMT/GDMA/CAN/SDIO 路径均无 partial

## 未覆盖项

- 所有目标型号的真机复测；
- 9 个 planned 模型；
- CardputerZero ARM64 Linux 启动、显示和外设桥接。
