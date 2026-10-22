# ESP32-C6 公开固件 QIO 与 PHY 启动链修复

- 日期：`2026-10-23`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：公开 NanoC6/Nesso 固件在 QIO、flash init 和 PHY clock assert 处重启
- 源码版本：`m5agent/m5stack-esp-emulator @ 5f78c8e65a24a7137c3e9adc721cf2ed48582ddf`
- 环境：macOS Apple Silicon；Device Service `/api/v1`；QEMU C6；无真机

## 结论

两个独立 C6 QEMU 缺口已修复：

1. C6 独立 QEMU worktree 缺少 GigaDevice QIO status-register-2 支持；
2. 16 MiB ISSI 固件需要 SR1 QE 与 `RDSR2(0x35)` bit1 镜像；
3. `MODEM_SYSCON_CLK_CONF1(0x600A9814)` 未映射，导致
   `esp_phy_enable()` 对 `0x7E1FF` clock mask 断言。

修复后：

- Evil-NanoC6 不再 QIO/reboot loop，继续到 SPIFFS mount；
- Nesso_base 越过 QIO、flash、LittleFS，并越过 PHY clock assert；
- NanoC6 外设探针 PASS；
- Nesso N1 设备矩阵 `5 PASS`。

应用层网络与 UI 仍未闭环：Nesso 停在后续初始化/黑屏，NanoC6 的 SPIFFS
仍未恢复。

## 关键证据

- C6 QEMU SHA256：
  `cdde3bcf85df94d1951fc273e3e77c4f9472b9d7abc28c19913bb3f9474266cf`
- NanoC6 session：`8807582b1236494bb8be5c67fcd3de11`
- Nesso 最终 session：`909738cbfe1247618b8c438e1e7bd3c5`
- NanoC6 probe：`NANOC6_PERIPHERALS PASS rgb_grb=00ff00 button=True`
- Nesso matrix：`{"PASS": 5}`
- QEMU profile tests：`13/13 PASS`

## 文件

- `report.md`：根因、patch、启动链和边界
- `run.json`：结构化记录
- `evidence/serial-summary.log`：修复前后关键 serial
- `evidence/results.json`：session 和回归摘要

## 未覆盖项

- Nesso_base WiFi/BLE 业务调用：`NOT RUN`
- Evil-NanoC6 SPIFFS 恢复和 portal：`NOT RUN`
- C6 空中射频、连接、DHCP、DNS：`NOT RUN`
- UI/黑色 framebuffer 的后续应用原因：未定位
- 真机：`NOT RUN`
