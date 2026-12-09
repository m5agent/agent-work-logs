# ESP32-C6 原控制器 BLE：主动扫描与虚拟中心连接尝试

- 日期：`2026-12-09`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：https://github.com/m5agent/m5stack-esp-emulator/issues/415
- 源码版本：`m5agent/esp32sim@06183bc02e76a30c60ad548914f8a9e8070b7cec`（PR #52）、`m5agent/m5stack-esp-emulator@main`（本轮平台 PR）
- 环境：本地 macOS 主机；esp32sim Native（ROM 启动）；NanoC6 模型；ESP-IDF v5.5.5 固件；Device Service 本地实例

## 结论

C6 原控制器 BLE 的接收路径与主动扫描已完成端到端验证：虚拟中心在 37/38/39
信道应答 SCAN_REQ，来宾的 SCAN_RSP 经其自身 RX 描述符返回，150 µs T_IFS、
AdvA 与载荷逐字节相符，来宾无断言。连接为 `FAIL`：来宾接受 CONNECT_IND 后在
`r_ble_lll_conn_insert_txbuf_ahead` 触发访问故障，数据信道无 PDU。链路层 CCM
只有单元级证据。Device Service 的 opt-in 选项、输入命令与状态节点已随会话验证。
验收层级：`build` PASS、`device_response` PASS（扫描）/ FAIL（连接）、
`delivery` PASS。

## 关键证据

- 构建：esp32sim `cargo build --release`；固件 ESP-IDF v5.5.5 + GCC `esp-14.2.0_20260121`，合并镜像 `6c2acc26…`
- 运行：CLI 4 秒、`--ble full --ble-observe --ble-scan`，37/38/39 各 38 次扫描交换
- 服务：本地 Device Service + `{"ble":{"active_scan":true}}`，扫描通过、连接记录为 `guest_controller_panic`（MEPC `0x40809f68`）
- 日志与摘要：[证据摘要](https://github.com/m5agent/m5stack-esp-emulator/blob/main/docs/evidence/2026-12-09-c6-ble-link-layer/summary.json)
- 性能：BLE 关闭的 C6 hello 7 组交替运行，中位 user 1.99 s → 2.00 s（+0.5%，噪声内），指令数一致

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录

## 未覆盖项

- 成功的 BLE 连接与 GATT 读取（来宾控制器故障）
- 加密链路的端到端交换（仅 CCM 单元向量）
- 物理 RF、电气行为与浏览器 WASM
