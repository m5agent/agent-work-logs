# ESP32-C6 复位域修复独立复审

- 日期：`2026-12-10`
- 结果：`PASS`（合并完成；物理硬件与两项边界为 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：[esp32sim#57](https://github.com/m5agent/esp32sim/pull/57)、[m5stack-esp-emulator#451](https://github.com/m5agent/m5stack-esp-emulator/pull/451)
- 源码版本：`m5agent/esp32sim @ 380d20b2`（评审 head `0d4c09a9`）、`m5agent/m5stack-esp-emulator @ 90b70477`（base `762f863c`）
- 环境：macOS arm64、Rust 1.100.1、Python 3.12.14、Node 20.20.2；独立 Device Service 端口 19261/19262

## 结论

复审确认 C6 的 `MODEM_RST_CONF` Wi-Fi 基带/MAC 复位与 `RST_POWERON` 断电域实现与
C6 TRM §8.1 及 ESP-IDF v5.5.5 复位路径一致，RUNTIME-12/13 在本机独立复现并修复；
Tab5 的 C6 sidecar Wi-Fi 正常。fork #57 与平台 #451 均已按 merge commit 合并，
里程碑标签已推送。

## 关键证据

- 构建：`script/bootstrap-esp32sim-runtime.py` 从合并提交构建，二进制 `736bc17d…`，
  162 个 test binary `2325` 通过；clippy native/wasm 通过。
- 平台：`2682` 项通过、`11` 跳过；Node contracts、四个 validator、docs contracts 通过。
- 来宾：NanoC6 `SW_CPU` 复位后 `REVIEW_AFTER_WIFI True 10.0.2.15` 与 CONNACK
  `20020005`；Nesso N1/CoreS3 14 次热复位后主机复电 `WARM_BOOT count=0 raw=1 idf=1
  store=00000000`；Zigbee、BLE 加密、StopWatch 保存重启均 PASS。
- 详见 [report.md](report.md) 与 [evidence/summary.json](evidence/summary.json)。

## 边界

物理硬件/RF、带鉴权云会话、P4/classic 断电域、fork wasm build/smoke、Tab5 撤权 A/B
为 NOT RUN。回滚见 report.md。
