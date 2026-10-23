# Core2 单 QEMU 板级/WiFi/BLE 统一运行时

- 日期：`2026-10-23`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：在全部 S3 设备后继续推进热门 ESP32 LX6 设备，先不做 Tab5
- 源码版本：`m5agent/m5stack-esp-emulator @ 4896046`（功能提交 `0297cf9` + radio 边界 correction）
- 环境：macOS Apple Silicon；ESP-IDF 5.5.4；UIFlow2 2.5.3；QEMU Core2 OpenMAC/HCI worktree；Bumble；无真机

## 结论

环境门控的 Core2 现在可以通过一个 Device Service lease、一个完整 16 MiB
上传镜像和一个 `m5core2` guest，同时运行 320x240 显示/触摸、
AXP2101、INA3221、MPU6886、PCF8563、NS4168 扬声器、
SPM1423 麦克风、OpenMAC WiFi DHCP/受控 HTTP 和 UART1 HCI BLE NUS。

此前 Core2 的 WiFi 和 BLE HCI 是两个独立 lane。新 profile
`core2-unified` 将两者与板级外设合入同一进程并提供统一的
serial/frame/QOM/network/evidence。

早期在 `UNIFIED_CORE2_IO_CONFIG_READY` 处使用 QMP
`stop -> qom-set -> cont` 会稳定触发 interrupt-watchdog cache crash。
改成 guest 运行时直接 `qom-set`、不暂停 CPU 后，连续 `3/3` 首轮 PASS。
这不等于消除 Core2 更广泛的 cache 启动边界，但本次统一路径可稳定复现。

本结论仅为 simulation-only，不满足真机验证门。

## 关键证据

- standalone unified runner 连续 `3/3` 首轮 PASS；
- Core2 设备外设矩阵 `6/6 PASS`；
- 平台测试 `145/145 PASS`；
- `RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`；
- Device Service 上传镜像 SHA256
  `d6c377088848f59c66f11563a13ba039be6b5a3b0e4e2ca641ae7b27c682512e`；
- 一个 `core2-unified` lease 的 `/network` 返回
  `kind=m5stack-core2-unified-qemu-proof`、`status=PASS`；
- WiFi 扫描到 3 个虚拟 AP，关联 `myssid`、DHCP 和受控 HTTP 200；
- BLE peer 完成 scan/connect/NUS subscribe/write/notify；
- Device Service evidence ZIP 为 `3647841` bytes，包含 serial、QEMU
  logs、BLE peer、画面、扬声器 PCM、麦克风输入、QOM、network evidence、
  隔离 flash 和 manifest。

## 文件

- [`report.md`](report.md)：架构、cache/watchdog 根因、执行、验证与边界
- [`run.json`](run.json)：机器可读结果
- [`evidence/image-provenance.json`](evidence/image-provenance.json)：镜像分段哈希
- [`evidence/standalone-primary/`](evidence/standalone-primary/)：统一 runner 证据摘要
- [`evidence/matrix/`](evidence/matrix/)：Core2 外设矩阵摘要
- [`evidence/device-service/`](evidence/device-service/)：Device Service 网络、状态、画面与摘要
- [`evidence/manifest.redacted.txt`](evidence/manifest.redacted.txt)：证据哈希清单

## 未覆盖项

- 真机 Core2 与真实 WiFi/BLE 射频、扬声器、麦克风和触摸；
- 公网 DNS/TLS/任意 Internet 访问；
- WPA2/WPA3、RF 范围/吞吐或共存；
- 原生 ESP32 Bluetooth controller/radio 模型；
- Core2 更广泛的 cache/PSRAM 启动稳定性修复；
- 当前里程碑 full 67-case matrix 未由本记录重跑。
