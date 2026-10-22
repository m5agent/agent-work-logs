# esp-emulator Device Service 1.1.0：审查工作流验证

- 日期：`2026-10-22`
- 结果：`PASS`（模拟器 API/证据链）／`NOT RUN`（真机与网络）
- 工作类型：`report`
- 源码版本：`esp-emulator` @ `67fbd3e`
- 环境：本机设备服务 API `1.1.0`；隔离虚拟 StickS3 session

## 结论

1.1.0 已把此前审查工作流的高优先级缺口补齐，并经过真实 API 调用验证：

- `wait` 支持 serial/frame readiness；
- evidence ZIP、静态固件分析、QOM list/snapshot/diff、flash hash/snapshot/diff；
- session events、artifact list/delete、v1 设备目录增强、旧 `/api/*` 鉴权；
- OpenAPI 1.1.0，共 28 path。

实测 `ready=true` 时 session 仍可能是 `booting`；审查应以 `ready` 和证据为准，不能只看 `running`。

## 关键证据

- `evidence/smoke-summary.json`：readiness/evidence/QOM/flash/events 结果
- `evidence/firmware-analysis.json`：静态镜像、chip、分区表、app 分析
- `evidence/evidence-manifest.json`：evidence ZIP 的 manifest
- `evidence/frame.png`：UIFlow2 首帧
- `evidence/serial.log`：串口原始日志

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `design/`：更新后的集成设计与剩余 API 草案
- `skill/`：更新后的固件审查 Skill

## 未覆盖项

- 真机烧录/启动/功能验证：`NOT RUN`
- 网络模拟与 pcap：`NOT RUN`（服务仍 `network=false`）
- 多租户/不可信固件隔离：`NOT RUN`
- 容量 `429 + Retry-After`：代码路径已确认，未做并发压测
- 旧 API token 鉴权：代码路径已确认，当前服务未配置 token，未做运行时 401 验证
