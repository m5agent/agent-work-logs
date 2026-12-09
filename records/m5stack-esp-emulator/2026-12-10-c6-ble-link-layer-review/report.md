# C6 BLE link-layer 二期独立评审报告

## 背景与目标

`m5agent/esp32sim` PR #52（base `ded278d7`，head `06183bc0`）为 ESP32-C6 原控制器加入
RX 描述符接收路径、主动扫描和一个脚本化虚拟中心；`m5agent/m5stack-esp-emulator` PR #445
（base `38546587`）把运行时 pin 到该提交，并给 Device Service 会话加 opt-in
`{"ble":{...}}` 选项、`kind=ble` 输入和 `/machine/soc/ble` 观测环。

本轮工作不是作者自证，而是：读 diff、自己构建、自己跑功能与性能、判断是否可合并、
处理 pin 与合并顺序、清理现场。

## 评审发现

### 可合并的部分

- **RX 路径**：`ble_mac.rs` 把收到的 PDU 与 28 字节元数据写入来宾 RX 描述符链，推进
  链路状态 RX 游标与 idle 位，并在 DMA 提交后拉 BT MAC 中断源 4；DMA 写走实际 SRAM
  并 `bump_code` 失效缓存。虚拟对端只注入空口帧，不向来宾注入 HCI。
- **时序**：SCAN_REQ 在广播结束 +150 µs，SCAN_RSP 在请求结束 +150 µs；空口时长
  `(pdu+8)*8`，与观测的 296/176 µs 一致；AdvA 取自来宾 `r_ble_phy_set_dev_address`，
  跨交换不变。
- **CCM**：`ble_ccm::tests` 的向量用 OpenSSL（python-cryptography `AESCCM`，
  nonce `1122330080a0a1a2a3a4a5a6a7`，AAD `02`）独立复算，密文与 MIC 全部一致；
  错密钥与错误方向均被拒绝。计数器 39 位 + 方向位、`header & 0xe3` 掩码符合 Core
  Vol 6 Part E。
- **非 BLE 来宾零成本**：`devices()` 只在 `ble_mac.enabled()` 时进入 `#[cold]`
  `service_ble_mac`；实测 3 秒 hello 配对 7 组无差异。
- **服务面**：选项只接受 C6 原生会话（`cores3`/qemu 均 409 `not_supported_on_runtime`），
  非法字段 400 `invalid_ble`；pin 缺 `c6-ble-link-layer` 时 409（用去掉该 feature 的
  lock 副本实测）；会话记录与 snapshot 回显选项；`/input` 的 `connect`/`read-uuid`
  先校验后下发；观测环按 `serial.read` 权限剥离。
- **文档诚实性**：CLI/esp32c6 文档、gap register、validation ledger、backlog 与
  evidence summary 都把连接标成 FAIL，没有暗示可用。

### 连接故障的证据（供后续一次性定位）

作者 evidence 里已经给出关键线索：模型首次处理连接窗口时链路状态 `+96`
（`4081a7fc`）与 `+104` 都是有效指针，故障发生在之后。本轮用来宾 ELF 与 map 定位到
精确指令：

```
40809f60: lw   a6,96(s5)    # s5 = 0x4081a6b4，连接链路状态
40809f66: mv   a1,a6
40809f68: lw   a5,4(a1)     # 故障：a1 == 0（MTVAL 0x4）
```

即 `r_ble_lll_conn_insert_txbuf_ahead +0x84` 在 TX 头已经被置空之后再次进入插入循环。
模型本身从不写 `+96`/`+104`（`ble_mac.rs` 只写 `+0`、`+8`、`+20`、`+24`、`+36`、
`+48` 与加密字段），所以差异不在“少写一个字段”，而在 TX 完成/ACK 的时序：模型在
首个连接事件就发送空 PDU 并置 `sent`，随后 `PeripheralSend` 复用缓存描述符、
`acknowledge_tx` 把 `+0` 游标钉在最后一个描述符并置 `TX_IDLE`。后续应对比真实硬件的
“首个连接事件发送主机 LL CP PDU”顺序，确认模型是否过早 ACK 掉来宾唯一的 TX buffer；
在 C3 模型上已有可用的虚拟中心连接实现，可作为对照。

### 非阻断的小问题

- `ble-command` 服务操作的门控是 `ble_link_observation().is_some()`，即依赖
  `--ble-observe` 是否开启；Device Service 总是加 `--ble-observe`，但语义上应门控在
  `ble_enabled()`。
- 平台 API sweep inventory 之前被整体 `json.dumps(indent=2)` 重排（224 行噪声），
  本轮已恢复原格式，只保留 `contract_sha256` 一行变化。

## 执行

```sh
# 运行时（评审自己的 worktree）
ESP32SIM_ROM_DIR=<roms> python3 scripts/bootstrap-esp32sim-runtime.py \
  --output-dir .work/esp32sim-runtime --source <esp32sim clone> --with-c6 --with-classic
# 固件（IDF v5.5.5 + esp-14.2.0_20260121）
idf.py -C .work/c6-ble-server -DIDF_TARGET=esp32c6 reconfigure && cmake --build ... --parallel 4
python3 .work/merge_bin.py .work/c6-hello/c6-ble-server/build runs/ble_server-merged-4MB.bin
# 功能
python3 tests/firmware/nanoc6_ble_link/run_service.py --base-url http://127.0.0.1:19180 \
  --token-file .work/token --image .work/runs/ble_server-merged-4MB.bin --output ... --connect
# 性能（同一把 heavy 锁内，基线与分支交替 7 次）
esp32sim --chip c6 --board m5stack-nanoc6 --boot rom --rom <c6 rom> --flash-mb 4 \
  --flash-image runs/c6-hello-merged-4MB.bin --console none --max-seconds 3 --no-dump
```

## 结果

| 检查 | 结果 |
| --- | --- |
| 固件重建哈希 `6c2acc26…` | PASS（与作者一致） |
| 扫描交换（CLI / 服务） | PASS，37/38/39，T_IFS 150 µs |
| 默认会话（无 `ble`） | PASS，无 `--ble`、无记录键、串口与改动前一致（sha `0c0ceab3…`） |
| 选项负路径（非法/非 C6/缺 feature） | PASS，400/409 符合契约 |
| 连接 / GATT 读取 | FAIL（`0x40809f68`，0 数据 PDU） |
| 性能（3 s hello，7 对） | PASS，中位 2.94 s vs 2.94 s（均值 2.943 vs 2.936） |
| clippy（native、wasm jit-tests） | PASS |
| `cargo test -p esp32c6 -p esp32sim` | PASS |
| 平台全量单测 2661 项 | 3 failures + 7 errors，全部环境因素，重跑 OK |
| 四个校验器 / `check_pr_scope` / `git diff --check` | PASS |
| 平台 CI @ `23896c04` | success |

## 合并

- esp32sim #52：`--merge` → `dbd246c3bd8a1f38f0cc2ce242ce067adeb184ba`（tree 等于 `06183bc0`，#50 当时仍未合并）。
- 平台 #445：先恢复 inventory 格式、把 lock 的 `ref`/`commit` 指到 `dbd246c3`，head
  `23896c04`，CI success，`--merge` → `cfa5b33e89cfa2a9c4eaa17ec552be5973ebc014`。
  `origin/main` 的 lock 现为 `dbd246c3`。

## 未覆盖与风险

- 连接、链路层加密端到端未通过，RUNTIME-11 仍 OPEN。
- esp32sim fork 无 GitHub Actions 运行记录，只有本地 clippy/测试；平台 CI 覆盖 Python 侧。
- 未在物理硬件、浏览器 WASM 或其它板卡上验证。
- 运行时二进制嵌入提交号，因此 `06183bc0` 与合并提交的二进制 SHA 不同（tree 相同）。
