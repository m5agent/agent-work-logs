# Tab5 虚拟烧录能力与网络模拟方案

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`report`
- 问题来源：确认模拟设备能否统一联网，以及 Tab5 暂缓全外设后是否仍可烧录和运行固件
- 源码版本：`m5agent/m5stack-esp-emulator @ aa53d4647b07b06ee5025f1228a16ee216a5b819`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；UIFlow2 2.5.3；无真机

## 结论

Tab5 不是“完全不能用”。当前已验证：真实 `esptool` 分块写入 16 MiB 虚拟
Flash、逐字节校验、从同一份镜像启动 UIFlow2，并到达 1280×720 的
`TAB5_UI_DRAWN` 标记。C6 ESP-Hosted 网络协处理器也正常启动。

Tab5 的限制是：

- 当前烧录验证针对仿真构建和仿真分区布局，不等于任意生产镜像都能原样烧录；
- 动态 I2C、音频、摄像头、USB Host、SDIO、控制器级触摸和 IP2326 状态机仍暂缓；
- WiFi/P4-C6 网络只确认了协处理器启动，尚未完成 UIFlow2 联网端到端验证。

网络方面，`esp-emu` 已具备 WiFi SoftAP、WPA2/WPA3、DHCP、user/TAP 网络和
`hostfwd` 能力，可以作为第一阶段网络测试通道；当前 QEMU 板级通道里的
PHY 只是 bring-up stub，不能据此认为设备已联网。建议先做独立的网络测试通道，
再决定是否把 WiFi 和板级外设合并到同一个 QEMU 实例。

设备覆盖需要分开看：S3/C6/P4 可以先复用 `esp-emu` 网络通道；Core2 的
ESP32 LX6 不在当前 `esp-emu` 原生目标列表中，仍需要独立的 WiFi/PHY 路径；
CardputerZero 现有的是独立 Linux 以太网路径，不是 WiFi。

## 关键证据

- `evidence/tab5-flash-probe-summary.json`：烧录、哈希、启动和网络边界摘要
- `evidence/esptool-verification.txt`：六段 `write-flash` 与逐字节校验结果
- `evidence/p4-boot-tail.txt`：P4 ROM、UIFlow2 启动和 1280×720 UI 标记
- `evidence/c6-hosted-tail.txt`：C6 ESP-Hosted 2.12.6 SDIO 启动
- `evidence/platform-tests.txt`：平台测试 49/49 PASS
- `evidence/verification-summary.txt`：本轮结论与 NOT RUN 项

## 文件

- `report.md`：完整分析、执行过程和验证边界
- `run.json`：结构化结果
- `evidence/`：脱敏后的启动、烧录和测试摘要

## 未覆盖项

- Tab5 UIFlow2 通过虚拟 WiFi 完成 DHCP/DNS/TCP/UDP 的端到端测试：`NOT RUN`
- Tab5 动态 I2C、音频、摄像头、USB Host、SDIO、ST7123 控制器和 IP2326：`NOT RUN`
- 真实 Tab5 烧录和联网：`NOT RUN`
