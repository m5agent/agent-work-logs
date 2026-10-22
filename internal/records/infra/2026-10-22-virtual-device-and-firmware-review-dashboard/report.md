# 虚拟设备中心与常驻固件审查接入报告

- 日期：2026-10-22（Asia/Shanghai）
- 目标仓库：`m5agent-dashboard`
- Base commit：`bd7a6f5`
- 修复 commit：`50100a6`
- 工作类型：只读聚合适配器与前端信息架构扩展

## 1. 背景

本机新增两个关键常驻模块：

1. 虚拟设备中心：提供共享 WASM/QEMU 运行时、分板 profile、固件烧录、串口、画面、输入、QOM 和证据包；
2. 固件审查服务：读取 Burner Agent Review 待审列表，执行模拟器审查并持久化任务、批次、证据和统计。

原有看板只有真实硬件测试中心；固件审查适配器还是“未上线”占位，且健康路径与现网服务不一致。

## 2. 设计取舍

### 虚拟设备不伪装成物理节点

虚拟型号可以同时创建多个 lease，而物理节点是独占设备。若直接把虚拟型号塞进 `devices`，会错误显示为
“在线节点”，并丢失容量和 session 语义。因此新增：

- `virtual_devices`：型号、能力、覆盖状态、flash/display/features；
- `virtual_sessions`：lease 状态、设备、串口字节数、首帧与设备状态可用性；
- `virtual_device_summary`：总型号、可用/部分覆盖、活动/总容量。

活动虚拟 session 同时映射为统一任务，`source=virtual-device`。

### 固件审查保留独立通道语义

审查任务按 `source=firmware-review` 进入统一任务流，但不伪装成硬件任务。独立 `firmware_review` 摘要包含：

- 待审数量与待审项；
- queued/running 任务数；
- `SIM_VERIFIED`、人工复核、失败统计；
- 最近任务、批次和自动提交开关。

适配器只保留看板需要字段，主动剔除 `evidence_dir` 和任何凭据。服务当前 `/api/health` 路径与原占位代码的
`/health` 不一致，本次按真实接口修正。

## 3. 前端

- 总览设备指标同时显示真实在线数与虚拟可用型号数；
- 真实设备卡之后增加虚拟中心容量摘要和型号 chips；
- 底部新增 Review Lane，显示待审、执行中、SIM_VERIFIED、人工复核/失败、下一项和最近结论；
- 设备页改为 Physical Nodes + Virtual Device Fleet + Virtual Leases + Physical Signals；
- 任务页来源标签增加 Virtual Device 与 Firmware Review；
- Demo 忙碌态新增 1 个运行中虚拟 lease、1 个已停止 lease 和审查队列。

所有新区域继续使用 keyed DOM reconciliation，不引入新的整块刷新路径。

## 4. 验证

```text
node --check backend/static/app.js    PASS
pytest tests -q                       15 passed
GET /api/snapshot                     HTTP 200
adapter_errors                        []
```

实时摘要：

```text
services_up / services_total = 7 / 8
virtual_devices_total        = 14
virtual_devices_ready        = 12
virtual_sessions_active/max  = 0 / 8
firmware_pending             = 4
firmware_active              = 0
firmware_verified            = 1
```

浏览器验证：

- 总览显示虚拟中心摘要和 Review Lane；
- 设备页显示 14 个虚拟型号，Tab5 为 partial，CardputerZero 为 unavailable；
- 任务页出现 Firmware Review 来源记录；
- Demo 虚拟 session 显示 running/stopped，StickS3 型号进入 BUSY；
- 960 px 与 390 px 视口均无横向溢出；
- 新模块在 5 秒刷新后保持 DOM 节点和滚动位置；
- 浏览器控制台无错误。

## 5. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| data_behavior | PASS | 两个真实服务 API 聚合成功，计数与目录一致 |
| visual_or_physical | PASS | 实际浏览器验证四个页面/状态，无控制台错误和横向溢出 |
| delivery | PASS | 代码提交与常驻看板重启完成 |
| live virtual session | NOT RUN | 只读原则，未创建 session；映射由测试与 Demo 验证 |
| hardware | NOT RUN | 本轮不涉及物理设备操作 |

## 6. 边界与回滚

- 虚拟设备网络能力当前为 disabled，Tab5 为 partial；面板如实展示，不将其视为完整覆盖。
- `SIM_VERIFIED` 只代表模拟器通道，不等于硬件 PASS。
- 回退 `50100a6` 并重启 `com.m5agent.dashboard` 可恢复旧看板。
