# Tab5 云端授权启动撤权修复

## 目标

修复官方 UIFlow2 Tab5 在 esp32sim 会话启动时失去 UIFlow 云端出站授权的问题，保持
CoreS3/NanoC6/经典板卡行为不变，并证明写可执行区仍会撤权。

## 结论

`PASS`（virtual-device validation）。根因是 Tab5 的 ESP-Hosted C6 无 factory 分区、
otadata 擦除，IDF v5.4.2 bootloader 首启写入 `0xd000` 的 OTA 选择项；运行时
`hosted_radio` 把该数据区分区当作可执行 Flash 测量，而 P4/C6 共享租约。修复后
Tab5 官方默认会话 `granted` 并收到匿名 MQTT `20020005`，写空闲 OTA 槽仍
`revoked: executable_flash_modified`。

## 交付

- fork PR [#60](https://github.com/m5agent/esp32sim/pull/60)，head
  `02de5f9eadf06ff3736b3e6c58ca2bed14c8214b`
- 平台 PR [#454](https://github.com/m5agent/m5stack-esp-emulator/pull/454)，head
  `e9e6ee30f8d4da7cd85d734b7f84e068e020dd72`，runtime lock
  `02de5f9e…`

## 关键证据

- 修复前 `7d29ed94` P4 二进制 `4898c6f2…`：擦除 otadata →
  `[c6] boot: Set actual ota_seq=1 in otadata[0]` 与
  `cloud egress revoked: executable_flash_modified`；预置
  `ota_seq=1/ESP_OTA_IMG_VALID` 后不写、不撤权。
- 修复后运行时：Tab5 默认 `c6406f9f…` → `granted`、`TAB5_MQTT_REPLY 20020005`；
  Tab5 测试镜像 `9c7e1478…` 写 `0xff0000` 空 `ota_0` → `revoked`；
  CoreS3 `e6dbb1cf…` / NanoC6 `48071928…` 默认仍 `granted`。
- Rust、clippy、workspace 测试与平台套件、validators、Node contracts 结果见
  [evidence/summary.json](evidence/summary.json)。

## 目录

- [report.md](report.md)：根因、修复、命令、证据与边界
- [run.json](run.json)：结构化身份与状态
- [evidence/summary.json](evidence/summary.json)：仓库内证据摘要副本

## 边界

物理 Tab5/C6、真实云端账号配对与云端下发、WebREPL、Tab5 复位后重连与授权保持
均为 `NOT RUN`。
