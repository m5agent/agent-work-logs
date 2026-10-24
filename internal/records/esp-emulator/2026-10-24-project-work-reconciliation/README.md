# ESP Emulator 当前工作重整与 Core2 长跑证据绑定

- 日期：`2026-10-24`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ 0aacd1579468e4a899b347ce9e278918cf9095a4`
- 基线版本：`386cb8f520d93e9a44c12cf5897f419124e5ec30`
- 环境：macOS Apple Silicon；Python 3；patched QEMU；Core2 UIFlow2 v2.5.3 镜像与匹配 ELF

## 结论

完成一次面向后续维护的代码和文档重整：

- `AGENTS.md` 只保留稳定工程约束，不再复制 profile 数、固件样本数、测试数和
  长稳结果；
- 当前能力、Backlog、验证台账、运行时缺口和自动快照之间的职责重新对齐；
- 修正 Core2 PSRAM 描述：物理 8 MiB、QEMU 非 native-controller 4 MiB 模型和
  native-controller `-m 0` 路径必须分开；
- 修正 `RUNTIME-03` 首错：AXP `0x34/0x4a` 读取成功后，下一条实际事务发往
  `0x51` 且无 ACK，迹象指向 BM8563 RTC-candidate 的 controller/board-bus
  routing，而不是已证实的 PMIC 寄存器错误；
- 自动快照不再只显示每台设备的第一个 blocker，而是完整列出所有 blocker；
- Core2 runner 在首个 lease 前冻结 firmware/ELF/QEMU 哈希，结束时拒绝资产
  漂移，并低频采样 host RSS。

Core2 完成了 1 个 `7200s` active-BLE WiFi/公网/GATT/frame/pcap 行为保持，
但运行期间 QEMU 路径被临时 AXP trace build 替换，旧 runner 只在结束时计算
哈希，因此不能把该轮写成 artifact-bound 两小时 milestone。结果为
`DIAGNOSTIC_PASS`。

## 关键证据

- 平台套件：`332/332 PASS`，0 skipped；
- runtime coverage、peripheral catalog、QEMU profiles、catalog generator 和
  project snapshot：`PASS`；
- 101 个 evidence JSON：可解析；
- Ruff `E9/F`、compileall、`git diff --check`：`PASS`；
- GitHub Actions run `40096045325`：`platform-contracts` 和
  `network-namespace-policy` 两个 job 均 PASS；
- Core2 `7200s` 诊断：session 全程 running，结束 HLI `45/45`、events 36、
  ACLs 9，errors/queue/dropped/peer-close 为 0；
- artifact binding：启动前观测 QEMU `e65c6f5…`，结束时路径为
  `d970ddb…`，故 mark `artifact_bound=false`；
- 物理硬件：`NOT RUN`。

## 文件

- `report.md`：改动、验证、证据和边界
- `run.json`：机器可读记录
- `evidence/verification.summary.json`：聚合校验和长跑摘要

## 未覆盖项

- 未用新版 runner 重跑 artifact-bound `7200s` gate；
- 未验证超过 120 轮 reconnect；
- 未关闭 `RUNTIME-02/03/04`；
- 未完成 bit-exact BT controller/baseband、物理 cache/PSRAM、RF 或真机；
- 未重跑完整 UIFlow2 外设矩阵；本轮没有共享外设控制器改动。
