# NanoC6 BLE 链路加密与加密 ATT：独立评审与合并

- 日期：`2026-12-10`
- 结果：`PASS`（功能复验、CI、两次合并）；`PARTIAL`（RUNTIME-11 的基带/PHY 仍开放）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5agent/m5stack-esp-emulator/issues/415
- 源码版本：[esp32sim `922b50e0`](https://github.com/m5agent/esp32sim/commit/922b50e0df2d149fd010e7c66aa5c53f8a50d205) → 合并 [`8c0f0431`](https://github.com/m5agent/esp32sim/commit/8c0f0431ec81017cfc0cfaf62835856c13fbe2e9)（tag `m5-milestone-c6-ble-encryption-20261210`）；平台 [`b3bd5125`](https://github.com/m5agent/m5stack-esp-emulator/commit/b3bd5125f83e8564573392d1292cf4434dd45a80) + 重新锁定 `073812da` → 合并 [`a78b4ed1`](https://github.com/m5agent/m5stack-esp-emulator/commit/a78b4ed1f1bf7d33456c01c33f665a47d4f3cb5a)
- 环境：macOS 共享主机（10 核）；NanoC6 原生 esp32sim（ROM 启动）；ESP-IDF v5.5.5 `b774170f`；RISC-V GCC `esp-14.2.0_20260121`；Rust stable 1.100.1；Node 20.20.2；Python 3.13.15；评审自有 Device Service 实例

## 结论

以评审自己的 worktree、运行时、合并镜像和 Device Service 实例复现了作者的 NanoC6 加密结论。
匹配测试 LTK：来宾发明文 `LL_START_ENC_REQ`，双向加密 `LL_START_ENC_RSP` 的 MIC 均通过，
同一链路计数器 3 的加密 ATT Read/Response 通过校验并返回 `Hello World says Neil`。错 LTK：
首帧中心响应在来宾 CCM DMA 处 MIC 失败，来宾以 `0x3D`（串口 `reason=573`）断开并重新广播。
明文连接回归、默认 UIFlow2 NanoC6 Wi-Fi、C6 802.15.4 Zigbee 回归均通过。

合并镜像复现为 `f862f4a3…`。运行时二进制哈希跨工具链不可复现（本机 1.100.1 为 `cd891dfd…`，
1.99.1 为 `3494e294…`，作者记录 `39ea1000…`）；同一提交、同一 tree、同一用例均通过，因此功能
结论不依赖该哈希。合并 `8c0f0431` 的 tree 与已测 PR head 完全相同。

验收层级：`build` PASS、`review` PASS、`transport`/`device_response` PASS、`delivery` PASS。

## 关键证据

- 构建：esp32sim `cargo test --release --workspace -- --include-ignored --skip external_`
  2,309 项通过、0 失败；原生与 WASM Clippy（`-D warnings`）通过；平台全量 2,664 项 OK（11 项条件跳过）、
  四个校验器、`test_prepare`、`compileall`、Node 合约通过。
- 固件：同一 IDF/编译器重建 4 MiB 合并镜像 `f862f4a370b9a71d9e329ca64efc568aef9ea075908a0e9137cae44d259cdeb5`，
  与作者一致。
- 加密会话（正例）：`LL_ENC_REQ`（SKDm/IVm 固定）、`LL_ENC_RSP`、明文 `LL_START_ENC_REQ`、
  两个加密 `LL_START_ENC_RSP`，计数器 0 的 MIC 双向通过；加密 ATT Read/Response 计数器 3；
  `[ble-att] ... text="Hello World says Neil" MIC verified counter=3`。
- 加密会话（负例）：`[ble-ccm] controller DMA MIC failure counter=0`，串口
  `server: disconnected reason=573` 后重新 `server: advertising`，无加密成功标记与 ATT 值。
- 独立 CCM：OpenSSL（Python cryptography）按 Core 派生会话密钥并解出两个 `06` 起始响应、
  计数器 3 的 `030004000a1000` 与 `160004000b` + 值；负例 `InvalidTag`。Bluetooth Core 样例
  （LTK/SKD/IV、计数器 0/1 双向）在本地独立复算与单元测试常量一致。
- 默认 Wi-Fi：UIFlow2 NanoC6 默认会话 DHCP Discover/Offer/Request/ACK 各 1，`network=CONFIGURED`；
  默认会话拒绝 `encrypt-test-bond`（HTTP 409 `unsupported_input`）。
- Zigbee：802.15.4 light/coordinator 加入、关断、重入、离网与重启 PASS，IEEE 前后一致。
- 门禁：`check_pr_scope.py`、`git diff --check` PASS；平台 PR 在重新锁定后的 head 上两条 hosted
  check 全绿后合并。

- [完整报告](report.md)
- [结构化记录](run.json)

## 文件

- `report.md`：代码/规范对照、执行命令、证据与限制
- `run.json`：结构化执行记录

## 未覆盖项

- 完整 BLE 基带/PHY 事件与 `BT_BB`、`BT_BB_NMI`、`BLE_TIMER`、`BLE_SEC`（源 5/6/9/10）：`NOT RUN`
- 物理 RF、电气/时序、真机：`NOT RUN`（仅 virtual-device validation）
- 浏览器 WASM BLE、SMP 配对、加密暂停、并发 Wi-Fi/BLE：`NOT RUN`
- esp32sim fork 没有任何 GitHub Actions 运行（仓库现状），fork 侧只能本地复跑；平台侧 CI 为准
- 一个已知文档瑕疵（fork `docs/cli.md` 第 73 行仍写 C6 中心/加密“未验证”）留作后续修正，
  未在合并后改动运行时源码/文档提交，以保持证据与合并提交的绑定
