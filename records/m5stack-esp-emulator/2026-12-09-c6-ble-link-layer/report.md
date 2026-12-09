# 报告：C6 原控制器 BLE 主动扫描与连接尝试

## 目标

延续 RUNTIME-11：让标准 ESP-IDF BLE 示例在模拟的 ESP32-C6 上与虚拟对端互通。
本轮验收：接收描述符/DMA 与主动扫描、连接与 GATT 读取、固定测试密钥的链路层
加密、Device Service opt-in 选项；非 BLE 会话保持零额外成本。

## 环境

- esp32sim 分支 `t3/p0-runtime11-c6-ble-phase2`，base `ded278d7`（`m5/main`）
- ESP-IDF `b774170ff46c393eeb5e495ea37936038d3f4f4f`，RISC-V GCC `esp-14.2.0_20260121`
- C6 mask ROM `788e1d38…`；NanoC6 模型（4 MiB Flash）
- 固件：`examples/c3-ble-server` 以 C6 目标构建（NimBLE GATT 服务器，128 位 UUID）
- Device Service：本地实例，运行时由 `bootstrap-esp32sim-runtime.py` 从上述提交构建

## 改动

esp32sim PR #52：

- `ble_air.rs`：1M 空口（白化、CRC、AA、T_IFS、信道映射）与虚拟中心（CONNECT_IND、CSA #1、LL_VERSION_IND、ATT read-by-type）
- `ble_mac.rs`：RX 描述符写回（28 字节元数据 + PDU）、AA/CRC 匹配、链路状态游标与 idle 位、连接窗口、TX 描述符
- `ble_ccm.rs` / `ble_aes.rs`：LE ACL AES-CCM 与 `0x600A9400` CCM 寄存器组；MIC 失败不发布明文
- CLI：C6 `--ble-scan`、`connect`/`disconnect`/`central-stop`/`read-uuid`/`encrypt-ltk`

平台 PR：

- `{"ble":{}}` / `{"ble":{"active_scan":true}}` opt-in 选项（默认关闭，仅 C6，运行时需 `c6-ble-link-layer`）
- `kind=ble` 输入命令与 `/machine/soc/ble` 观测节点
- 运行时 pin 到 esp32sim #52 head

## 执行与证据

1. 构建：`cargo build --release`；ESP-IDF `idf.py reconfigure` + `cmake --build`
2. CLI 扫描（4 s）：

```text
[ble-observer] rx channel=37 us=73862 aa=8e89bed6 pdu=201bde8c6ed51edc02010611074b9131c3c9c5cc8f9e45b51f01c2af4f
[ble-central] rx channel=37 us=74308 aa=8e89bed6 pdu=030c010000000002de8c6ed51edc
[ble-observer] rx channel=37 us=74634 aa=8e89bed6 pdu=041ade8c6ed51edc1309424c4520536572766572204578616d706c65
```

   SCAN_REQ 位于广播起点后 446 µs（296 µs 空口 + 150 µs T_IFS），SCAN_RSP 位于请求结束后 150 µs；37/38/39 各 38 次；载荷与固件一致；无从设备断言。
3. 连接尝试：CONNECT_IND 于 1,218,622 µs 发出；来宾随即

```text
Guru Meditation Error: Core  0 panic'ed (Load access fault)
MEPC : 0x40809f68   MCAUSE : 0x00000005   MTVAL : 0x00000004
```

   `0x40809f68` 符号化为 `r_ble_lll_conn_insert_txbuf_ahead`，读取链路状态 `+96` 的 TX 描述符头为 0。数据信道 0 个 PDU，GATT 读取未完成。
4. Device Service：本地实例会话，扫描 `{"37":1,"38":1,"39":1}`、`connect_ind_count=1`、`connection.status=guest_controller_panic`；会话证据 ZIP `243fc7a8…`。
5. 性能：`c6-hello` 30 s、BLE 关闭，7 组交替：基线 `ded278d7` 中位 1.99 s，本分支 2.00 s（+0.5%），每次 4,800,000,000 周期。

## 测试

- `cargo clippy --workspace --all-targets -- -D warnings` PASS
- `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` PASS
- `cargo test --release --workspace --no-fail-fast`：全部目标通过，除需要 `tools/fetch-p4-firmware.sh` / `tools/fetch-s31-firmware.sh` 拉取镜像的用例（本机无这些输入）
- 平台 unittest、四份 `--check` 校验与 `check_pr_scope.py`

## 边界

- 连接与加密的端到端行为为 FAIL / NOT RUN
- 物理 RF、电气、功耗与浏览器 WASM 为 NOT RUN
- 一个固件/运行时/设备的扫描结果不转授其他镜像或板卡
