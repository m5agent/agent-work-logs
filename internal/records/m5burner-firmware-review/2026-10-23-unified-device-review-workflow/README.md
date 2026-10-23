# 固件审查服务：Device Service 1.4.0 工作流对齐

- 日期：`2026-10-23`
- 结果：`PASS`（审查控制面与虚拟设备 smoke）／`PARTIAL`（被测 oMLX 固件功能结论）
- 工作类型：`service_debug`
- 源码版本：`dev.bot/firmware-review-service` @ `dbeb266`
- 环境：本机常驻审查服务；Device Service `1.4.0`；隔离 StickS3 虚拟 session

## 结论

审查流程已从“板级 QEMU + 另一个 network lane”改为以实时设备目录和同一 guest 证据为准：

- 已验证 UIFlow2 unified probe 使用 `qemu-unified`；
- 任意 StickS3 社区固件声明网络功能时，使用同一 guest 的
  `qemu-wifi + uiflow2-sticks3-wifi`，避免被 bundled BLE probe 错误阻塞；
- `runtime=network` 只保留为独立诊断，不再与另一个 session 拼接成完整设备 PASS；
- 输入测试按设备真实 `touch/input` 能力执行，A/B 翻页要求两个键分别改变画面；
- 每个 job 生成带各层状态和 evidence SHA-256 的 `review-report.json`；
- 提交前写本地 intent，超时进入 `SUBMIT_UNKNOWN`，不自动重复提交。

`oMLX Mate 0.2.1` smoke 的最终状态为 `manual_review / SIM_PARTIAL`：内容、静态检查、
虚拟烧录、启动/UI 和 device-state 通过；A/B 翻页未通过双键验证，同一 guest 网络数据面为
`PARTIAL/NOT RUN`。Burner 提交未执行。

## 关键证据

- `evidence/smoke-summary.json`：实时 API、执行路径、各层状态和边界
- 源码提交：`dbeb266`
- 静态检查：源 BIN SHA-256/大小匹配；`app0` 有效，`app1` 为空 OTA 槽
- 启动/UI：135×240，非黑像素 `32400`，8 种颜色
- 交互：`key:a`、`key:b` 均被接受，但未观察到双键翻页证据
- 网络：同一 `qemu-wifi` guest，`status=PARTIAL`，`network_data_plane=NOT RUN`
- 安全：静态字符串 `REVIEW`；恶意软件/木马检测 `NOT RUN`

## 文件

- `report.md`：完整改造、执行和验证报告
- `run.json`：结构化记录
- `evidence/smoke-summary.json`：脱敏 smoke 摘要

## 未覆盖项

- 物理硬件烧录、电源、串口、屏幕和功能验证：`NOT RUN`
- A/B 翻页与网络数据面：`PARTIAL`
- 恶意软件/木马动态检测：`NOT RUN`
- 其他设备型号和批量并发：本轮 `NOT RUN`
- Burner 审核结果提交：`NOT RUN`，`submit_enabled=false`
