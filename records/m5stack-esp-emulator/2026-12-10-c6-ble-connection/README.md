# C6 BLE 连接、GATT 读取与断开

- 日期：`2026-12-10`
- 结果：连接、ATT 读取与断开 `PASS`；加密 `FAIL`/`NOT RUN`
- 工作类型：`implementation`
- 问题来源：https://github.com/m5agent/m5stack-esp-emulator/issues/415
- 源码：`m5agent/esp32sim` `6cad9892`（PR #53，base `m5/main` `dbd246c3`）；`m5agent/m5stack-esp-emulator` `5e061d0f`（PR #446，base `main` `cfa5b33e`）
- 环境：本机 macOS（共享 10 核）；esp32sim Native（ROM 启动）；NanoC6 模型；ESP-IDF v5.5.5 + GCC `esp-14.2.0_20260121`；Device Service 本地实例（端口 19185）

## 结论

`r_ble_lll_conn_insert_txbuf_ahead+0x84` 的空指针不是 TX ACK 过早，而是模型缺了
控制器在 CONNECT_IND 后立刻查询的 MAC 实时信息寄存器：`0x600A1960`/`0x600A1964`
（最后发送/接收缓冲头）与 `0x600A1550[8]`（PHY 链路状态）。补齐后连接不再复位。
随后按控制器语义修正连接 RX（游标留在已交付描述符、`+20[27]` 取反）与 TX（链路
状态 `+0` 是暂存缓冲而非所有权位），并修掉虚拟中心「队列 PDU 在上一包已确认后
不发送」的问题。

NanoC6 原控制器 + NimBLE 现在完成：扫描 → CONNECT_IND → CSA#1 跳频 →
`LL_FEATURE_RSP`/`LL_VERSION_IND` → Find-By-Type-Value/Read-By-Type/Read →
`Hello World says Neil` → `LL_TERMINATE_IND` → 重新广播。

验收层级：`build` PASS、`transport`/`device_response` PASS（连接、ATT）、
`data_behavior` PASS（读取值）、`delivery` PASS（两个 PR）；加密 `FAIL`。

## 关键证据

- Device Service 会话（`{"ble":{"active_scan":true}}`）：扫描 37/38/39 各 2 次，
  T_IFS 150 µs；1 个 CONNECT_IND；数据信道 3/5/8/13/18/23/25/28/30/33/35；
  来宾 LL opcode 9/12；ATT opcode 7/9/11；值
  `48656c6c6f20576f726c642073617973204e65696c`；断开 reason 531 后重新广播。
- 原生 CLI 两次运行一致，各 70 行数据信道观测。
- 非 BLE C6 `hello_world`：7 组交替，基线中位 0.74 s、分支 0.73 s，均值均 0.734 s，
  1,600,000,000 周期、0 异常、1,010 中断。
- 加密：来宾对 `LL_ENC_REQ` 回 `LL_REJECT_EXT_IND 0x06`，无 `LL_START_ENC`。

## 文件

- `report.md`：根因、修复、执行与边界
- `run.json`：结构化记录
- `evidence/serial-tail-redacted.log`、`service-summary.json`、`connection-observations-summary.json`

## 未覆盖项

- 加密链路（固定 LTK 的配对路径）、物理 RF/电气、浏览器 WASM
- fork 无 GitHub Actions，只跑了本地 clippy/tests
