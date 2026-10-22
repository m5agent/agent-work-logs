# 固件审查接入 esp-emulator：模拟器执行通道

- 日期：`2026-10-22`
- 结果：`PASS`（模拟器 API + reference smoke）／`NOT RUN`（真机）
- 工作类型：`report`
- 问题来源：用户要求将固件审查执行门槛从“必须真机”改为“模拟器或真机”
- 源码版本：`esp-emulator`（本地工作树，未修改）
- 环境：本机设备服务 API v1.0.0；隔离虚拟 StickS3 session

## 结论

已完成 esp-emulator 真实 API 核对、能力矩阵整理与 StickS3 reference 虚拟 session smoke。
**模拟器可以作为独立执行通道**：`flash.verified=true`、串口可读、framebuffer 可抓、QOM 单点可读、
session 可停止。审查工作流与 Skill 已改为 `SIM_VERIFIED / HW_VERIFIED / SIM_PARTIAL` 三分。

关键限制已确认：`session.state=running` 不是应用就绪；实测 running 时串口只有 ESP-ROM、画面全黑，
约 8 秒后才出现 UIFlow2 首帧。因此应用 PASS 必须额外要求串口 marker 或非空/预期首帧。

## 关键证据

- `design/ESP-EMULATOR-INTEGRATION.md`：API 实测、流程、缺口与建议
- `design/esp-emulator-api-requests.openapi.yaml`：可直接给开发 Agent 的 API 变更片段
- `design/DESIGN.md`：更新后的总设计（v0.2）
- `evidence/sticks3-running-black.png`：running 时全黑帧（174 B，sha256 `613777…c5c0`）
- `evidence/sticks3-after-8s-ui.png`：约 8 秒后 UIFlow2 首帧（17,389 B，sha256 `a75f61…b7e1`）
- `evidence/sticks3-serial-after-8s.json`：串口证据（ROM + I2C 初始化日志）

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `design/`：集成设计与总设计副本
- `skill/`：更新后的可交付 Skill

## 未覆盖项

- **真机烧录/启动/功能验证：NOT RUN**。
- 网络模拟：`network=false`，未覆盖 Wi-Fi/DNS/TCP/局域网行为。
- QOM 枚举/批量快照、flash 前后 diff、统一 evidence bundle：esp-emulator 当前尚未提供。
- 未用待审固件做模拟器执行；本轮仅用 reference UIFlow2 验证服务链路。
