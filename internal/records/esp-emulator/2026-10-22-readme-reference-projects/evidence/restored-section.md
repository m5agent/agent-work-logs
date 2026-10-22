## 参考项目与致谢

本项目的多主控适配和验证流程参考了以下公开项目：

- zqqf16/M5StopWatch-QEMU：StopWatch QEMU 适配、板级模型与早期 UI 验证思路。
- espressif/esp-emulator：ESP32-C3/C6/P4 RISC-V 运行时、esptool 下载接口、
  UART/GDB 控制能力。
- espressif/qemu：ESP32/S3/P4 QEMU SoC 与板级模型的源码基础。
- m5stack/uiflow-micropython：UIFlow2 固件构建、板型配置和 MicroPython API。
- m5stack/M5GFX 与 m5stack/M5Unified：显示、触摸、板型探测和设备外设路径。
- espressif/esp-toolchain-docs：QEMU 与 esptool/ESP-IDF 联调文档。
- m5stack/m5stack-linux-dtoverlays：CardputerZero Linux 设备树 overlay。
- CardputerZero/FactoryTest：CardputerZero 外设、音频、摄像头和电源参考。
- Linux 与 Bouffalo SDK ES8389 驱动：寄存器布局与编解码控制路径。
- Linux r8152 与 CoreChips SR9900A 数据手册：USB 控制与以太网数据面参考。
- Genesys Logic GL852G 数据手册：Hub 身份和 USB 2.0 行为参考。

完整 URL 与说明以恢复后的 `README.md` 为准；许可边界见
`THIRD_PARTY_NOTICES.md`。
