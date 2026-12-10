# NanoC6 BLE 链路加密与加密 ATT：独立评审

## 1. 目标与范围

对两个 PR 做独立评审并（在全部检查通过后）合并：

- esp32sim fork PR #54：C6 虚拟中心与来宾完成 Link Layer Encryption Start，并在加密链路上完成 ATT Read；错 LTK 负控。
- 平台 PR #448：Device Service `ble encrypt-test-bond`（含 `mismatch`）输入、NanoC6 三会话证据、运行时锁定与权威文档更新。

验收层级：`build`、`review`、`transport`、`device_response`、`delivery`。物理 RF/真机不在范围。

## 2. 代码与规范对照

### 2.1 会话密钥派生（Core Vol 6 Part B §5.1.3.1）

`esp32c6/src/ble_ccm.rs` 新增 `Cipher::from_ll_halves`：SKD = SKD_C‖SKD_P（LL 八位组序）整体反转后作为
AES-128 数据块，LTK 同样反转为 AES 密钥，得到 sessionKey；IV = IV_C‖IV_P 按 LL 八位组序拼接。
用独立 OpenSSL（Python cryptography）以 Core 样例 `LTK 4C68…01BF / SKD_C ACBD…0213 / SKD_P 0213…6879 /
IV_C BADCAB24 / IV_P DEAFBABE` 复算，得到 `99AD1B5226A37E3E058E3B8E27C2C666`，与规范样例一致。
单元测试 `bluetooth_core_encryption_start_and_data_vectors` 的 4 组空口常量（计数器 0 双向 `9f cda7f448`、
`a3 4c13a415`；计数器 1 双向长报文）用同一 OpenSSL 实现逐字节复现。

### 2.2 CCM nonce、方向位与 AAD

`nonce = 39-bit packet counter (LE5) ‖ direction(bit39) ‖ IV(8)`；AAD 为 1 个八位组的 LL 头并按
`0xe3` 掩掉 SN/NESN/MD。样例 B1=`0001 03` 与规范一致。中心→外设方向位为 1，外设→中心为 0；
本次会话抓包用两种方向分别解出 `06`，说明方向位约定符合规范而不是“双方自洽的错误”。

### 2.3 Encryption Start 顺序（Core Vol 6 Part B §5.1.3.1）

外设在 `LL_ENC_RSP` 后发明文 `LL_START_ENC_REQ`；中心以计数器 0 回加密 `LL_START_ENC_RSP`；
外设再以计数器 0 回加密 `LL_START_ENC_RSP`。`ble_air.rs` 的 `Security` 状态机新增
`WaitingForStartRequest`/`WaitingForStartResponse`/`Encrypted`：数据（ATT）在收到并校验外设响应前
被 `pending()` 拒绝，符合“双方首帧 MIC 通过后才可发数据”。Espressif 控制器
（IDF v5.5.5 `ble_ll_ctrl_start_enc_send`）同样由外设发起，可交叉确认角色。

### 2.4 计数器与重传

每个方向独立计数；只有被确认的加密帧推进 TX 计数器，只有新鲜（SN 未被确认过）的加密帧推进 RX
计数器；重传沿用同一计数器；空 PDU 不加密也不计数（`ble_mac.rs` 的 `pdu[1] != 0` 门限）。证据中
ATT 两侧均为计数器 3，且由 OpenSSL 用计数器 3 验签，说明计数序列无偏移。

### 2.5 来宾控制器路径（无 Python 假值）

首个中心加密响应写入来宾 RX 缓冲区后，由来宾控制器在一次真实的 CCM DMA 中解密：`bus.rs` 在
DMA 完成回调里用 DMA 的 `source`、`counter`、`direction` 关联最近一次交付的缓冲区
（`ccm_received`），认证成功后据 DMA 计数器初始化链路 RX 计数器。此后数据帧由 MAC 模型用
来宾写入 link state 的 key/IV/方向校验。虚拟中心的密钥运算全部在 Rust 模型内，Python 侧只读
QOM/串口/证据。

### 2.6 固定测试 LTK 的定位

`esp-soc/src/ble/peer.rs` 新增 `encrypt-test-bond`（`00 01 … 0F` 公开测试数据）与 `mismatch`
（首字节取反）。示例 `examples/c3-ble-server/main/main.c` 在 NimBLE sync 回调里安装
“isolated virtual LE central fixture” 的固定 bond（对端为虚拟中心的合成公共身份）。
平台文档称 “public NanoC6 fixture/test bond”，CLI 与 Device Service 文档均说明这是测试夹具；
`encrypt-test-bond` 仅在启用 `ble` 选项的会话可用，默认会话返回 409。没有把它描述为正常用户的
安全能力。

### 2.7 发现（非阻断）

1. `esp32c6/src/ble_air.rs:349`：中心侧对端 MIC 失败时只置 `stopped` 并输出
   `reason=0x3d`，没有像规范要求的那样发送 `LL_TERMINATE_IND`(0x3D)。本 PR 覆盖的路径里是
   来宾先失败并主动断开，因此未被触发；建议后续补上对端 MIC 失败的终止帧。
2. `esp32c6/src/ble_mac.rs:448`（`staged_tx`）与 `:476`（`acknowledge_tx`）：TX 描述符链和尾部
   回收是按 IDF v5.5.5 控制器行为推断的启发式，仅由来宾用例覆盖，没有单元测试；建议后续补
   描述符链的最小回归。
3. `cli/src/lib.rs:411`：`encrypt-test-bond` 也报 “encrypt-ltk requires C6 full BLE” 文案，仅是提示
   不准确。
4. `docs/cli.md:73`（fork）：选项表仍写 “the C6 central and encryption paths are not yet verified”，
   与本 PR 的正文和证据矛盾。修改它会让 PR head 变化，从而与已验收的运行时提交脱钩，故未在合并
   前改动；建议后续单独修文档。
5. 运行时二进制 SHA 跨工具链不可复现：同一提交 `922b50e0` 在 Rust 1.100.1 下重建为
   `cd891dfd…`，在 1.99.1 下为 `3494e294…`，作者记录 `39ea1000…`。平台 lock 不记录二进制哈希，
   身份由提交号与自洽的 manifest 决定；功能结论用评审自己的运行时独立复验。

## 3. 复跑命令与结果

### 3.1 esp32sim fork

```sh
tools/fetch-rom-elfs.sh roms && tools/fetch-micropython.sh && tools/fetch-p4-firmware.sh
ESP32SIM_ROM_DIR=$PWD/roms cargo test --locked --release --workspace -- --include-ignored --skip external_
cargo clippy --workspace --all-targets -- -D warnings
cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
```

结果：2,309 passed / 0 failed；两个 Clippy 均通过。`fmt` 未运行：fork 的 CONTRIBUTING 明确
“No rustfmt”，CI 也没有 fmt 步骤。提交后 GitHub 上没有 check-run（该 fork 仓库现状），
以本地复跑为准。

### 3.2 平台 PR head + 重新锁定

```sh
python3 -m unittest discover -s platform/tests -p 'test_*.py'
python3 tests/browser-qemu/startup_timing/test_prepare.py
python3 platform/tools/{qemu_profiles,peripheral_catalog,runtime_coverage,project_snapshot}.py --check
python3 -m compileall -q platform tests
npm run --prefix platform/tests test:contracts      # Node 20.20.2
```

结果：2,664 tests OK（11 conditional skips）；`test_prepare` OK；四个校验器 OK；`compileall` OK；
Node 合约 PASS。`check_pr_scope.py --base f3f88f2e --head 073812da` PASS（new evidence 7,838 B），
`git diff --check` PASS。重新锁定后两条 hosted check 全绿。

### 3.3 固件与运行时

- 合并镜像（IDF `b774170f`、GCC `esp-14.2.0_20260121`、bootloader@0 / pt@0x8000 / app@0x10000，
  4 MiB 0xFF 填充）：
  `f862f4a370b9a71d9e329ca64efc568aef9ea075908a0e9137cae44d259cdeb5`（与作者一致）。
- 运行时：`scripts/bootstrap-esp32sim-runtime.py --source <fork> --with-c6` 从 `922b50e0` 构建；
  1.100.1 → `cd891dfde3bae7bc76558249e56312b0516ab4a5ad533c6c1ef791f238cc52ee`。
- 合并提交 `8c0f0431` 的 tree 与 `922b50e0` 完全相同（`git diff` 为空），tag
  `m5-milestone-c6-ble-encryption-20261210` 指向该合并提交。

### 3.4 NanoC6 会话（评审自有实例）

| 用例 | 结果 | 关键观测 |
| --- | --- | --- |
| 匹配 LTK | PASS | 明文 `LL_START_ENC_REQ`；两个加密 `LL_START_ENC_RSP` 计数器 0 MIC 通过；`server: encryption status=0`；加密 ATT 计数器 3，值 `Hello World says Neil` |
| 错 LTK | PASS | `[ble-ccm] controller DMA MIC failure counter=0`；`server: disconnected reason=573`（HCI 0x3D）；重新广播；无加密成功标记/ATT 值 |
| 明文回归 | PASS | 扫描、连接、ATT 读取、`reason=531` 断开、重新广播 |
| 默认 UIFlow2 Wi-Fi | PASS | DHCP ACK=1，`network=CONFIGURED`；默认会话拒绝 `encrypt-test-bond`（409） |
| C6 Zigbee 回归 | PASS | light/coordinator 加入、关断、重入、离网、重启；IEEE 前后一致 |

正例空口片段（评审本次抓包，位置随跳频而变）：中心 `LL_ENC_REQ` 23 字节、外设 `LL_ENC_RSP`
13 字节、外设 `LL_START_ENC_REQ` `070105`、中心加密 `LL_START_ENC_RSP` 5 字节、外设加密
`LL_START_ENC_RSP` 5 字节。用 OpenSSL 独立解出两个 `06`；ATT 请求/响应分别在计数器 3 解出
`030004000a1000` 与 `160004000b` + 值；错 LTK 的首个中心响应用夹具 LTK 解签为 `InvalidTag`。

## 4. 合并

1. esp32sim #54：merge commit `8c0f0431ec81017cfc0cfaf62835856c13fbe2e9`
   （“Merge pull request #54 from m5agent/t3/c6-ble-encryption”），tag
   `m5-milestone-c6-ble-encryption-20261210` 已推送。
2. 平台 #448：在 PR 分支追加 `073812da`（lock `ref`/`commit` → `8c0f0431`），CI 全绿后
   merge commit `a78b4ed1f1bf7d33456c01c33f665a47d4f3cb5a`。合并后 `main` 的 lock 指向
   `8c0f0431`。
3. 无线上部署。

## 5. 限制

- 只做 virtual-device validation；物理 RF、电气、时序与真机 `NOT RUN`。
- 基带/PHY 其余事件与中断源 5/6/9/10 仍开放，RUNTIME-11 保持“进行中”。
- 浏览器 WASM BLE、SMP 配对、encryption pause、并发 Wi-Fi/BLE `NOT RUN`。
- 运行时二进制哈希不可跨工具链复现（见 2.7.5）；证据以提交号 + tree + 功能结果绑定。
