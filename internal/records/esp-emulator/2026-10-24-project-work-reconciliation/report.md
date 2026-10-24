# ESP Emulator 当前工作重整与 Core2 长跑证据绑定报告

## 背景

- 来源：用户要求完整整理当前代码和文档，并梳理已完成工作、待办和仍存在的模拟器
  差异。
- 现象：项目已有大量按日期积累的验证记录，但稳定工程入口仍复制动态计数和
  单次运行结论，容易把历史计划、诊断结果与当前发布门禁混在一起。
- 目标：建立单一、可执行的当前态与 Backlog，保留历史证据，同时审计 Core2
  7200 秒长跑是否满足资产绑定条件。

## 结论

文档层级已重新分离：

- 当前能力和风险只写在项目状态页；
- 未完成 Task、依赖和验收只写在 Backlog；
- 带日期的检查项写在验证证据台账；
- 运行时缺口有独立 ID 和关闭条件；
- 自动快照只生成设备、样本、Task 和测试规模；
- `AGENTS.md` 只保留稳定规则，不再复制动态事实。

代码侧修复了两个会导致后续审查误判的问题：

1. 长跑 runner 原先在结束时才计算 QEMU/firmware/ELF 哈希。现在首个 lease 前
   冻结输入，上传后核对 artifact ID，结束后比较 post-run 哈希；资产漂移会使
   aggregate gate 失败。
2. snapshot 生成器原先只展示每台设备的第一个 blocker，现改为展示全部 blocker。

## Core2 7200 秒结果

本轮 session 在 `core2-native-hci` profile 下持续 running 约 7200 秒。期间：

- WiFi association、DHCP 和受控 HTTP 保持 PASS；
- `example.com` 公网 DNS/HTTP 保持 PASS；
- 外部 Bumble peer 完成 scan/connect/NUS GATT/write/notify；
- 结束时 frame 非空、pcap 68392 bytes；
- native-HCI HLI `45/45`、events 36、ACLs 9；
- HLI errors、HLI/meta/TX queue、dropped、peer-close 和 last error 均为 0。

运行期间为了 `RUNTIME-03` 行为追踪临时重编了 QEMU。运行中进程继续使用已映射
的旧镜像，但旧 runner 没有记录启动时二进制，只在结束时 hash 路径。启动前最近
一次观测值为 `e65c6f5…`，结束时路径为 `d970ddb…`。因此本轮只能作为
`DIAGNOSTIC_PASS`，不能关闭 artifact-bound `7200s` gate。

观察到的 host RSS 样本从约 185 MiB 到约 938 MiB 波动，随后回落到约 370 MiB。
样本不呈单调增长，本轮不据此判定内存泄漏，也不设通过阈值；新版 runner 会
按固定间隔保存 RSS 序列。

## RUNTIME-03 修正

同一 public `UIFlow_Core2` 固件成功读取 AXP chip id `0x4a`。失败前的下一条
controller transaction 是 address `0x51` read，`start_rc=1`，表示没有设备
ACK；它没有再次访问 `0x34`。冻结 qstr 中 BM8563、
`disable_timer_interrupt` 和 `__read_byte` 的相邻关系与 `0x51` RTC 地址
共同指向 BM8563 路径。

因此当前首要缺口改为 legacy controller port/SCL/SDA pin 到板级物理 I2C bus
的 routing/handoff。不得通过把同一设备复制到多条 QEMU bus 来伪造兼容。

## 验证

- 平台测试：`332/332 PASS`；
- runtime coverage：`RUNTIME_COVERAGE_OK`；
- peripheral catalog：`PERIPHERAL_CATALOG_OK`；
- QEMU profiles：`QEMU_PROFILES_OK`；
- project snapshot：`PROJECT_SNAPSHOT_OK`；
- catalog generator：`generated 14 devices`；
- evidence JSON：101 个文件全部可解析；
- Ruff targeted `E9/F`、compileall 和 `git diff --check`：PASS；
- GitHub Actions run `40096045325`：两个 job PASS；
- 完整 UIFlow2 外设矩阵：`NOT RUN`，本轮无共享外设 controller 改动；
- 真机：`NOT RUN`。

## 验证边界

Core2 的 7200 秒网络、BLE 和画面行为有同 session 证据，但 QEMU 资产未在启动
前冻结，不能对外写成完整 milestone PASS。必须用新 runner 重跑后才能升级。

本记录不证明：

- 物理 RF、天线、WPA2/WPA3、功耗或射频安全；
- bit-exact Espressif BT controller/baseband；
- 物理 cache/PSRAM 时序；
- 任意 Core2 固件或任意 M5Stack 固件自动兼容。

## 风险与回滚

本轮没有不可逆设备操作。源码改动可通过还原 result commit `0aacd15` 回滚；
无固件二进制、ROM、凭据或设备唯一标识写入仓库。
