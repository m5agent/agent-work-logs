# M5Unified #464 M5StickS3 WiFiProv BLE 启动循环：M5Stack Arduino core 缺少 BLE 内存保留

- 日期：`2026-12-16`
- 结果：`PASS`（virtual-device validation 复现启动循环与 HLI Magic mismatch，并用同核心单行 workaround 对照通过；hardware validation `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#464](https://github.com/m5stack/M5Unified/issues/464)
- 源码版本：M5Stack Arduino core `m5stack:esp32@3.3.10-a`（内置 WiFiProv `3.3.10`）；
  上游 `espressif/arduino-esp32@3.3.13` 对照；作者对照 `espressif/arduino-esp32@2.0.18`
- 环境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32@3.3.10-a` +
  `m5stack:esp-x32@2601`；esp32sim 虚拟 StickS3（8 MiB Flash，`runtime=esp32sim`）

## 结论

该启动循环不是 M5Unified 或 M5StickS3 板级定义的问题，而是 **M5Stack Arduino core 3.3.10-a
内置 WiFiProv 缺少上游 arduino-esp32 的 BLE 内存保留修复**：

- 3.3.x 的 `initArduino()` 在未检测到 BLE 库时调用 `btMemRelease(BT_MODE_BLE)` 释放 BLE
  控制器内存；是否有 BLE 库链接由 `esp32-hal-alloc-ble-mem.h` 的构造函数设置
  `_bleLibraryInUse`。
- M5Stack 3.3.10-a 的 `libraries/WiFiProv/src/WiFiProv.cpp` 没有包含该头文件（上游在
  PR #12885 / commit `5992a0ebcee9c77057eb892de3eab78b48566a89` 修复，首个包含该修复的
  发行版为 3.3.12）。
- 因此 `WiFiProv.beginProvision(NETWORK_PROV_SCHEME_BLE, ...)` 在已释放的 BLE 内存上启动
  控制器，触发 `HLI Magic mismatch: 3fc9f474, fadebead` 并进入启动循环。
- 作者对照的 Espressif core `2.0.18` 属于 2.x，没有 3.x 的启动期 BLE 内存释放机制；
  因此该对照跨了核心大版本，并不是 M5StickS3 板卡目标导致的差异。

虚拟 StickS3 验证：

- 精确复刻作者的 sketch 用 `m5stack:esp32@3.3.10-a` 的 M5StickS3 构建后，虚拟串口出现
  与作者日志相同的 `HLI Magic mismatch: 3fc9f474, fadebead`，并持续重启/panic；
- 同一 sketch 在开头加入 `#include <esp32-hal-alloc-ble-mem.h>` 后（仍是同一核心
  3.3.10-a），串口打印 `[BLE] Provisioning started.`，10 秒观察期内无 HLI mismatch、
  无 panic、无重启。

## 关键证据

- 构建：精确复刻编为 8 MiB merged 镜像 SHA-256 `7b35dd40…f5692e`；workaround 版本
  SHA-256 `9b42fd66…f8397ad`，二者 app 大小均 1,189,296 bytes。
- 源码：`WiFiProv.cpp` 在 M5Stack 3.3.10-a vs Espressif 3.3.13 的 diff 只有缺失的
  `#include <esp32-hal-alloc-ble-mem.h>` 与 `network_prov_mgr_config_t` 零初始化。
- 运行：virtual-device validation；exact 变体 10 秒内出现 4 次 `Rebooting...`、
  8 行 HLI mismatch、5 行 Guru Meditation；workaround 变体出现
  `[BLE] Provisioning started.`，无重启。
- 脱敏：`evidence/` 中串口的 BD_ADDR 已替换为 `<redacted-mac>`，未保留 session id 与内网端点。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/sketch_exact.ino`：作者原始最小复现 sketch
- `evidence/sketch_workaround.ino`：同一 sketch + `esp32-hal-alloc-ble-mem.h` 对照
- `evidence/builds.txt`：工具链、FQBN、产物 SHA-256 与 ELF 符号事实
- `evidence/source-facts.txt`：核心源码位置摘录
- `evidence/wifiprov-3310-vs-3313.diff`：WiFiProv 源码差异
- `evidence/serial-exact-redacted.txt`：exact 变体串口脱敏片段
- `evidence/serial-workaround-redacted.txt`：workaround 变体串口脱敏日志
- `evidence/session-summary.json`：两次虚拟设备会话的脱敏摘要
- `evidence/issue-thread.md`：条目元数据与作者环境

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/464#issuecomment-7772165315>（1 条，英文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `37752b14ae65190909184f2a82e1b19f4a1dde5d`；回复原文见 `evidence/reply.md`

## 未覆盖项

- 实机 M5StickS3 与真实手机 BLE 配网全流程：`NOT RUN`（仅虚拟设备）。
- Windows + Arduino IDE 2.3.11：`NOT RUN`（本轮为 macOS + arduino-cli，核心版本相同）。
- 虚拟设备在 HLI mismatch 后报 `Core 0 Interrupt wdt timeout`，与作者实机的
  `Core 1 LoadProhibited` 不完全相同（HLI 地址与多个回溯帧一致）。
- M5Stack 官方 core 尚未发布包含上游修复的新版本；上游 3.3.12+ 修复是否被 M5Stack
  后续包合入需在更新后复验。
