# AirQUserDemo #19 RTC 唤醒间隔截断与 8 位计数回绕核对

- 日期：`2026-12-22`
- 结果：`PARTIAL`（virtual-device validation：core2 替代设备上的 I2C_BM8563 1.0.4 编码路径；code-level verification：AirQ 固件与 Web UI；实机与 AirQ 固件虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/AirQUserDemo/issues/19（作者 hsw，open，此前无评论）
- 源码版本：`m5stack/AirQUserDemo @ a2abd67f852b552949a02a40bb8711f2977f8a67`（tag `0.2.0`）
- 环境：macOS；arduino-cli 构建最小 BM8563 探针；本机 Device Service 设备列表与 core2（esp32sim）虚拟设备会话

## 结论

Issue 描述成立：

1. `AirQUserDemo.ino:1284` 在电池掉电路径调用 `bm8563.SetAlarmIRQ(db.rtc.sleepInterval)` 且忽略返回值；
   `I2C_BM8563` 1.0.4 在 `afterSeconds > 255` 时改用 1/60 Hz 源并按 `(afterSeconds / 60) & 0xFF`
   写 8 位计数，导致超过 255 s 被截断为整分钟（330 s -> 300 s），从 15360 s 起 8 位计数回绕
   （15360 s -> 0，86400 s -> 160 min = 9600 s）。
2. 在虚拟 core2（同一库版本、BM8563 模型）上用最小探针复现了返回值和 0x0E/0x0F 寄存器值：
   255 -> 255（0x82/255），256 -> 240（0x83/4），330 -> 300（0x83/5），15360 -> 0（0x83/0），
   86400 -> 9600（0x83/160）。
3. Web UI（`WifiConfigView.vue:269-276`）仅对超过 86400 的值显示带拼写错误 `84600s` 的提示，
   仍写入配置；`handleConnect()` 也不检查该提示，`AppWeb.cpp:425-428` 无范围校验。
4. 由此 `AirQUserDemo.ino:1205` 用完整 `sleepInterval` 做 ±3 s 判定时，截断后的实际唤醒间隔
   偏差超过 3 s，RTC 唤醒会被误分类。

作者建议的修复方向（限制/取整到 RTC 可表示值、使用 `SetAlarmIRQ()` 返回值、UI 与服务端校验）
与实测行为一致。

## 关键证据

- `evidence/verification.txt`：Issue 元数据、源码行号、库实现、设备 profile 列表与探针构建/结果汇总。
- `evidence/probe_serial.txt`：虚拟 core2 会话串口原始输出。
- `code/bm8563_probe/bm8563_probe.ino`：最小探针 sketch（固定 I2C_BM8563 1.0.4）。
- 探针镜像 SHA256：`e932b20906632e401ceffdbb6b1f29fe2a1cedf69d920424754b7443c32660f5`；
  虚拟设备会话：`de57862194fb46b0aa29d8c4001aa62b`（已停止并保留历史）。

## 文件

- `report.md`：完整核对报告
- `run.json`：结构化记录
- `evidence/verification.txt`：源码、库与设备核对记录
- `evidence/probe_serial.txt`：虚拟设备串口输出
- `code/bm8563_probe/bm8563_probe.ino`：可重建的最小探针
- `patches/`：不适用（未修改目标仓库）

## 未覆盖项

- 硬件验证：`NOT RUN`，本机无 AirQ 实机，未测量电池模式真实唤醒时间。
- AirQ 固件虚拟设备验证：`NOT RUN`，Device Service 当前 45 个 profile 中没有 AirQ；仅使用
  core2 替代设备验证同一 I2C_BM8563 1.0.4 库路径，未执行 AirQUserDemo 固件本身。
- 浏览器端完整 UI 流程：`NOT RUN`，Web UI 提示与保存逻辑为源码级核对。

## 已发布回复

- <https://github.com/m5stack/AirQUserDemo/issues/19#issuecomment-7964229867>（1 条，英文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `ff2eea945787e1985eb8e665108e84a3f0fc4e60`；回复原文见 `evidence/reply.md`
