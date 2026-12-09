# C6 BLE 连接、GATT 读取与断开：实现报告

## 背景

上一轮（`2026-12-10-c6-ble-link-layer-review`）记录：NanoC6 接受 CONNECT_IND 后在
`r_ble_lll_conn_insert_txbuf_ahead+0x84` 触发 `Load access fault`（MEPC
`0x40809f68`，MTVAL `0x4`），链路状态 `+96` 的 TX 描述符头为空，数据信道 0 个
PDU。评审猜测是 TX 完成/ACK 过早。

## 根因

用固件 ELF 反汇编与来宾 fn/insn trace 逐步定位：

1. 崩溃指令序列为 `lw a6,96(s5)` → `mv a1,a6` → `lw a5,4(a1)`，其中
   `s5 = [conn_sm+260]`（连接链路状态）。崩溃时 `+96` 在内存中仍是有效指针。
2. 单步 trace 显示执行的是 `0x40809f5c beq s1,a5` → `0x4080a0ea lw a6,8(sp)`，
   跳到 `0x40809f66`，`a6 = sp+8`。该槽位本应由 `r_ble_lll_sched_get_realtime_info`
   写出；该函数读取 `0x600A1960`/`0x600A1964`/`0x600A1550`，模型全部返回 0，
   于是 `a6 = 0`，取 `4(a1)` 即故障。评审的「ACK 过早」假设不成立。
3. 该函数还要求 `0x900` 当前项带 bit31/29/17；来宾用 `0x1960` 作为
   `insert_txbuf_ahead` 的「已发送缓冲」比较基准。

## 修复（esp32sim PR #53）

- 新增 `0x960`/`0x964` 实时信息寄存器：模型在 `receive()`/`acknowledge_tx()`
  写入最后 RX/TX 描述符指针（连同 `0x550[8]` 链路状态），CONNECT_IND 时用广
  播链路状态初始化。
- 连接 RX：游标留在已交付描述符（控制器自己前进），`+20[27]`（RX_IDLE）在
  交付时清零，因为 `r_ble_lll_current_rx_info_get` 把「有包待取」表示为该位
  的取反。广播链路保持原有「前进 + 置位」语义，扫描观测逐字节不变。
- 连接 TX：链路状态 `+0` 是「控制器暂存的缓冲」，高 16 位是标志位而不是所有权
  位；发送 `data_packet()` 读到的描述符，SN/NESN 取控制器回写到 `+20` 的值。
- 虚拟中心：队首 PDU 即使上一包已确认也要发送（原来是「上一包未确认才发」，
  导致 `read-uuid` 请求永远排队）；并忽略重传的上一阶段 ATT 页，不再因此丢弃
  整个读取。
- `ble-command` 服务操作改按 `ble_enabled()` 门控（原依赖 `--ble-observe`）。
- C6 示例启用 `sm_sc`/`sm_bonding`，供固定 LTK 夹具使用（加密仍未打通）。

## 验证

### Device Service（virtual-device validation）

会话选项 `{"ble":{"active_scan":true}}`，运行 `nanoc6`、固件
`ceb47b49…`（ESP-IDF v5.5.5，`ble controller commit:[4adb29e,7f63735]`），
运行时 `6cad9892`/二进制 `0582ba7b…`。

- 扫描：37/38/39 各 2 次交换，T_IFS 150 µs，SCAN_RSP 与固件逐字节一致。
- 连接：1 个 CONNECT_IND；数据信道按 CSA#1（`36→4→9→…`）。
- LL：来宾 `LL_FEATURE_RSP`（opcode 9）、`LL_VERSION_IND`（opcode 12）。
- ATT：Find-By-Type-Value（0x07）、Read-By-Type（0x09）、Read（0x0b）。
- 值：`48656c6c6f20576f726c642073617973204e65696c`（"Hello World says Neil"）。
- 断开：`server: disconnected reason=531`，随后重新 `server: advertising`。

### CLI

同一脚本（`connect` → `read-uuid` → `disconnect`）两次，串口标记一致，各 70 行
数据信道观测。

### 非 BLE 对照

基线 `dbd246c3` 与分支 `6cad9892` 各自独立构建目录，C6 `hello_world`、BLE 关闭，
7 组交替：中位 user 0.74 s / 0.73 s，均值 0.734 s / 0.734 s；每次
1,600,000,000 周期、0 异常、1,010 中断。

### 检查

- fork：`cargo clippy --workspace --all-targets -- -D warnings` 通过；
  `cargo test --release -p esp32c6 -p esp32sim -p esp-soc -- --skip external_` 通过
  （含新增的实时信息寄存器、连接/广播 RX 游标单元测试）。
- 平台：四个校验器、`check_pr_scope.py`、`git diff --check` 通过；2661 项单测中
  7 failures + 7 errors 均为环境（node 选项不支持、缺 `littlefs`、缺 fs fixture
  verifier），单独重跑文档快照测试 OK。

## 边界

- **加密 FAIL/NOT RUN**：来宾对 `LL_ENC_REQ` 回 `LL_REJECT_EXT_IND 0x06`
  （PIN or Key Missing），即使固件预置固定 LTK。未出现 `LL_START_ENC_REQ/RSP`
  或加密 ATT 读取；CCM 仍只到单元级。
- 物理 RF、电气、浏览器 WASM 为 `NOT RUN`。
- 一次 PASS 只覆盖上述固件 SHA、运行时与设备模型，不外推到其它镜像或真机。
