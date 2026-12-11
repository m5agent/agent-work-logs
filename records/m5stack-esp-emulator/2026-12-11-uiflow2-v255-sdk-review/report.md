# 评审报告：UIFlow2 v2.5.5 SDK 绑定复验（#472）

## 背景

上游 PR 声称在 esp32sim Device Service 上复验官方 UIFlow2 v2.5.5 的 StopWatch
与 StickS3 冻结绑定，并给出原版、同版本无补丁重建、候选三组判定；同时留下两个
已知问题：RTU async 坏 CRC 仍抛 `NoneType.data`，StopWatch BLE 会话准入 409。
本次评审需要续完中断的复核、验证证据身份、修复可修项并合并。

## 复核方法

- 独立审计：把仓库内 7 份证据摘要逐项回绑到原始 `report.json` 与证据 ZIP，
  核对 session、固件、padded 基数、会话固件、guest 源码、执行 ID、network
  peer（`unix-socketpair`、`host_ip_backends=0`、egress deny）与 UART 对端。
- 独立重跑：评审者自己的 Device Service 实例（端口 19251–19258），平台
  `57177407` 锁定的 esp32sim `b34c768a`；重跑 StopWatch 原版/候选、StickS3
  候选和两板候选 BLE。
- 修复验证：把 `0027` 应用到 v2.5.5 release 源码（六项候选 hash 校验通过），
  用 ESP-IDF v5.5.5 + 完整 Xtensa GCC 在容器内重建 StopWatch，再跑 RTU 用例。
- 静态/单元：完整平台套件、Node 合同、四个校验器、PR scope；窄测覆盖
  StopWatch BLE 准入与 `subscribe-hid`。

## 发现

### 1. 证据身份（通过）

审计脚本核对全部 13 个作者轮次：每个会话的固件 SHA、会话固件、执行 ID、UART
对端行、HTTP 请求体长度/SHA-256、TLS 负控与清理都与证据 ZIP 一致；两处 409
准入失败按原样保留。失败保留完整：首轮夹具错误、StickS3 未导出 M5UI、
两次 RTU 坏 CRC 异常。

### 2. 构建来源与可复现配方（通过）

`builds.json` 固定 SDK release `2d611096`、子模块、ESP-IDF `b774170f`、工具链
归档 SHA-256 与容器 digest；README 新增 release 构建配方（Linux ARM64、完整
工具链、`quilt`/`ninja`、各板 `pack_all`）。评审用同一配方与镜像重建修复候选，
`config.env` 与 `sdkconfig` 哈希与作者候选完全一致，说明板级配置未漂移。

### 3. RTU async 坏 CRC（候选未修复项，已补）

坏 CRC 时 `ModbusRTUFrame.parse_frame` 返回 `None`，`_read_registers_async`
直接访问 `resp_frame.data`，抛
`AttributeError: 'NoneType' object has no attribute 'data'`
（`modbus/master.py:306`）。该缺陷在 v2.5.5 基线即存在，不是候选补丁引入，
但候选补丁集未覆盖它。`0027` 在解析后返回既有的无响应结果，公开 API 得到空
列表；修复候选在真实 UART1 上返回 `[]`，并继续读回 `[1000,1001]`。
同步 `_read_registers` 有同形写法，本 PR 未改，保留为后续项。

### 4. StopWatch BLE 409（准入表遗漏，已补）

#468 引入 `S3_BLE_BOARDS = {m5stack-cores3, m5stack-sticks3}`，漏掉同为 S3 的
StopWatch，因此 `parse_ble_execution` 返回 409。补入后同一 UUID32 端到端会话
通过：广告 `0201060a094d3553444b4c494e4b050578563412`、连接回调句柄 1、
`get_client(0)` 同类对象、越界/断开后 `IndexError`、中央读回
`53444b5f424c455f56414c5545`、断开后恢复广播。

### 5. 独立重跑（通过）

六个会话与作者判定一致；原版失败全部保留。关键差异只在运行时 commit：
作者原轮次 `0117a782`/`0a4a25b7`，评审 `b34c768a`。

### 6. 门禁

完整平台 `2700` 项通过（11 跳过），Node `22.23.5` 合同通过，四个校验器
`RUNTIME_COVERAGE_OK`/`PERIPHERAL_CATALOG_OK`/`QEMU_PROFILES_OK`/
`PROJECT_SNAPSHOT_OK`，`check_pr_scope` 报 43 个新 blob、4,068,882 字节；
CI `platform-contracts` 与 `network-namespace-policy` PASS。

## 改动

- `platform/tools/device_service_esp32sim.py`、`platform/tools/device_service.py`：
  StopWatch BLE 准入与 `subscribe-hid` 文案。
- `platform/tests/test_device_service_esp32sim.py`：S3 BLE 支持板与 HID 用例。
- `patches/uiflow2-api/0027-*`：RTU async 无效回复修正与元数据。
- `tests/uiflow2/api_sweep/sdk_v255/{probe,run}.py`：坏 CRC 恢复读回、traceback、
  UART 对端寄存器顺序。
- 证据：`docs/evidence/2026-12-11-uiflow2-v255-sdk/independent-review-summary.json`、
  `rtu-fix-build.json`；权威页 backlog/status/ledger 与快照更新。
- `tests/uiflow2/api_sweep/inventory_api.source.json`：合同字节哈希随 OpenAPI
  文案更新。

## 未覆盖与风险

- 官方 UIFlow2 正式镜像仍待发布，`API-01-SDK` 保持打开。
- 同步 RTU 路径未修，且没有同会话失败证据。
- 物理硬件、RF、浏览器 WASM 为 `NOT RUN`；StickS3 v2.5.5 无 M5UI。
- 合并时 main 为 `57177407`；合并提交 `b34cacfa`，分支 `t3/p0-api-01-sdk`
  由评审重写后合并，原 `c7664567` 不再可达（内容经重排提交保留）。

## 清理

评审 worktree 与实现 worktree 已删除，对应本地分支已删除；构建容器
`--rm` 退出；未保留后台 guest 或服务。原始报告、ZIP、串口、构建日志与二进制
保存在本机私有归档 本机私有归档（未公开）。
