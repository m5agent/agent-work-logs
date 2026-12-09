# C6 BLE link-layer 二期：独立评审与合并

- 日期：`2026-12-10`
- 结果：`PASS`（扫描/服务/性能/合并）；连接仍为 `FAIL`（作者已声明，不阻断）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5agent/m5stack-esp-emulator/issues/415
- 源码版本：`m5agent/esp32sim@06183bc0` → 合并 `dbd246c3`；`m5agent/m5stack-esp-emulator@38546587` → 合并 `cfa5b33e`
- 环境：本地 macOS 主机（10 核共享）；esp32sim Native（ROM 启动）；NanoC6 模型；ESP-IDF v5.5.5（`b774170f`）+ GCC `esp-14.2.0_20260121`；Device Service 本地实例（19180 端口）

## 结论

独立复现了作者的全部可验证结论，并完成两次合并。主动扫描在 CLI 与 Device Service
会话里都通过（37/38/39 各完成交换，150 µs T_IFS，AdvA 稳定，SCAN_RSP 与固件逐字节一致）；
`{"ble":{"active_scan":true}}` 为 opt-in，默认会话的会话记录与来宾串口与改动前逐字节一致；
BLE 关闭的 C6 hello 3 秒负载 7 组配对运行无差异（中位 2.94 s，0.0%）。连接仍为记录的
`FAIL`（`r_ble_lll_conn_insert_txbuf_ahead` 访问故障），按任务约定不阻断，本记录给出
可继续定位的证据。

验收层级：`build` PASS、`review` PASS、`transport`/`device_response` PASS（扫描）、
FAIL（连接）、`delivery` PASS。

## 关键证据

- 构建：用评审自己的 worktree 与 `scripts/bootstrap-esp32sim-runtime.py` 从 `06183bc0`
  构建运行时（`be9e8004…`）；从合并提交 `dbd246c3` 重建为 `965f6be2…`（同一 tree，
  仅嵌入的提交号不同）。
- 固件：按平台 PR 的配方用同一 IDF 重建合并镜像 `6c2acc26…`，与作者证据哈希一致。
- 扫描（Device Service）：`37/38/39` 各 2 次交换，`us=73862/74308/74634`（296 µs 空口 +
  150 µs T_IFS），SCAN_RSP `1309424c4520536572766572204578616d706c65`。
- 连接：`MEPC 0x40809f68`，`MTVAL 0x4`，数据信道 0 个 PDU，GATT 读取未完成。
- 性能：`/usr/bin/time -p`，`--max-seconds 3`，基线与分支各 7 次交替；中位 user 2.94 s / 2.94 s。
- 平台：2661 项单测中 3 failures + 7 errors 均为环境因素，重跑为 OK；四个校验器、
  `check_pr_scope.py`、`git diff --check` 通过；平台 CI 在 `23896c04` 上 success。

## 文件

- `report.md`：完整报告（含连接故障的反汇编证据与后续建议）
- `run.json`：结构化记录

## 未覆盖项

- 成功连接、GATT 读取与加密链路端到端（来宾控制器故障，`FAIL`/`NOT RUN`）
- esp32sim fork 没有 GitHub Actions 运行，只能本地跑 clippy/测试
- 物理 RF、电气行为、浏览器 WASM
