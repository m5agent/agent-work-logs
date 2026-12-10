# NanoC6 BLE 加密与 ATT 验证报告

## 原始故障和修复

基线 `6647ee1b` 使用与上一轮相同的 NanoC6 固件 `ceb47b49…`。记录到
`LL_ENC_REQ → LL_ENC_RSP → LL_REJECT_IND 0x06`。诊断固件确认连接
对端身份匹配。来宾指令追踪显示 LTK 事件通过 HCI 进入 `ble_sm_ltk_req_rx`
并调用 `ble_store_read_our_sec`。NimBLE 初始化默认存储时改写了提前注册
的测试回调。在主机完成同步后注册回调，来宾遂命中固定 LTK。

外设在取得 key 后先发明文 `LL_START_ENC_REQ`。中心先后应答并验证双方
加密的 `LL_START_ENC_RSP`，然后开放 ATT。在建模过程中，空 PDU 占用 RX
缓冲导致来宾过早尝试 CCM，已确认的 TX 尾缓冲被重复读取，尾部完成状态
还阻止来宾结束加密控制过程。修正后，空 PDU 只推进链路序列，尾部完成位
让来宾回收 TX 描述符。来宾首帧 CCM DMA 的地址与已交付 RX 缓冲绑定，
成功后后续 CCM 计数器递增。

[Bluetooth Core 6.2 Vol 6 Part B](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-62/out/en/low-energy-controller/link-layer-specification.html) ·
[Bluetooth Core 6.2 Vol 6 Part C](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/Core-62/out/en/low-energy-controller/sample-data.html)

## 执行

- NanoC6 `m5stack-nanoc6`，4 MiB 合并镜像 SHA-256 `f862f4a370b9a71d9e329ca64efc568aef9ea075908a0e9137cae44d259cdeb5`，ESP-IDF
  `b774170ff46c393eeb5e495ea37936038d3f4f4f` 与 RISC-V GCC `esp-14.2.0_20260121`。
- 运行时 `922b50e0df2d149fd010e7c66aa5c53f8a50d205`，二进制 SHA-256 `39ea1000bb6ca620445b52ed94303a7fdb9e8958b73b55d6407563a6b5ce19a3`，
  ROM SHA-256 `788e1d38724aeb8fd974fa10c4a7b089c02627d35342ce84b9e0b12b239f3551`。由平台固定版本和服务控制补丁构建。
- 在三条会话逐一验证匹配 bond、错 LTK 和明文 GATT。用例脚本在
  `--encryption test-bond`、`--encryption mismatch` 和
  `--connect --require-connection` 模式分别执行。每条会话均先取 ZIP，
  随后 `purge=0` 停止并释放可写 Flash。[复现步骤](https://github.com/m5agent/m5stack-esp-emulator/blob/b3bd5125f83e8564573392d1292cf4434dd45a80/tests/firmware/nanoc6_ble_link/README.md)

## 结果

| 用例 | 判定 | 来宾与控制器证据 |
| --- | --- | --- |
| 匹配 LTK | PASS | `server: connect status=0`、`server: test bond matched`、`server: encryption status=0`。双向 START_ENC_RSP MIC 计数器为 0，双向 ATT Read MIC 计数器为 3，返回 `Hello World says Neil` |
| 错 LTK | PASS | 来宾同样命中 bond，首帧 CCM DMA MIC failure counter=0，`reason=573`（`0x3D`），恢复广播。无加密成功或 ATT 输出 |
| 明文 | PASS | 扫描、连接、ATT Read 和 `reason=531` 断开均通过，重新广播 |

OpenSSL AES-CCM 对匹配会话两帧握手和两帧 ATT 密文独立复算通过，
对错 LTK 密文返回 InvalidTag。[会话证据摘要](evidence/session-summary.json)

## 本地验证

- `cargo test --release -p esp32c6 --lib ble_` 通过 15 项。
- `cargo test --release --workspace -- --include-ignored --skip external_` 通过 2309 项，按 CI 排除 37 项外部夹具。
- 原生 `cargo clippy --workspace --all-targets -- -D warnings`、WASM
  `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` 及工作区 release build 均通过。
- `ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops` 通过 47 项。

- 平台首轮全量测试（Node 26.14.0）执行 2664 项，2649 项通过、11 项跳过，
  4 项因 Node 已移除 `--experimental-default-type=module` 参数而失败。
  四个生成契约验证器、浏览器合同命令、PR 范围检查及第二轮 Device Service 复验通过。
- C6 `hello_world` 关闭 BLE 后对基线和本分支交替运行 7 对。用户态 CPU 中位数
  为 0.39 s 与 0.40 s。串口 SHA-256 一致，每次均为 960,000,000 指令、
  960,000,000 周期、0 异常、606 次中断。[对照记录](evidence/ble-off-benchmark.json)

## 范围与回滚

虚拟设备验证只覆盖原生 NanoC6 单链路、预置 bond 和初次加密启动。
源 5/6/9/10 的独立中断、完整基带/PHY、并发 Wi-Fi/BLE、其他固件、
SMP 配对、加密暂停、真机与浏览器 BLE 均未验。平台锁可回退到
`6647ee1b0f923af638447b461299b08086451a7a`，并回退对应的服务命令。
