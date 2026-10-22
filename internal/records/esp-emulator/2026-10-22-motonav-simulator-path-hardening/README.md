# MotoNav StopWatch 模拟器启动与显示路径硬化

- 日期：`2026-10-22`
- 结果：`PASS`（模拟器 UI 与设备组回归通过；真机完整功能 `NOT RUN`）
- 工作类型：`code_change`
- 问题来源：MotoNav v7.12.3 StopWatch 固件在真机显示 UI，在模拟器黑屏并重启
- 源码版本：`esp-emulator @ 442d0e9faea6f5bbada669c4b31af783f1038210`；基线 `9ca5c476beb8cab97b31bce1ee880540df8e0c7d`；QEMU `da100c909249926b9f4458f18e4f2d216d08f51a`
- 环境：本机 Device Service、QEMU `m5stopwatch`、真实 StopWatch 历史证据

## 结论

最终回复里“固件相同但真机与模拟器行为不同”的判断成立，但初版候选原因过于笼统。
实际差异来自三个确定的停止点，而不是一个单独的 NVS 或板卡开关：

1. ESP32-S3 clock 模型没有保存 Bluetooth low-power divider，BTDM 回读为 0 后断言。
2. PHY/RWIP stub 的 busy 位不会清除，且缺少基带 ID；`r_rwip_time_get()` 和相关启动校验无法完成。
3. CO5300 模型只识别 UIFlow2 的 `[op, 00, cmd, 00]` QSPI 帧头，未识别 MotoNav 的 `[op, cmd, 00, 00]`，导致全屏像素写入被丢弃。

补齐后，同一 MotoNav BIN 在模拟器显示 `MotoNav / no link / MotoNav-0001 / fw v7.12.3`
启动页，画面与真机可见 UI 一致。reference UIFlow2 仍正常启动出帧。

## 关键证据

- 模拟器 MotoNav UI：`evidence/motonav-sim-final.png`，466x466，18,155 个非黑像素、36 色。
- 稍后稳定性帧：`evidence/motonav-sim-later.png`，页面继续更新且没有 assert/reboot。
- reference UI：`evidence/reference-uiflow2.png`，168,051 个非黑像素、512 色。
- BT LP clock 回读：`evidence/bt-clock-readback.log`。
- CO5300 两种帧头对照：`evidence/co5300-framing-comparison.log`。
- Device Service 会话摘要：`evidence/motonav-session-summary.json`、`evidence/reference-session-summary.json`。
- StopWatch 设备组：`evidence/stopwatch-matrix-summary.redacted.json`，6/6 PASS。
- 平台检查：`evidence/platform-tests.redacted.log`（80 tests OK）、`evidence/contract-checks.log`。
- 修复补丁：`patches/0001-motonav-rwip-and-co5300-framing.patch`，reverse-check 通过。

## 文件

- `report.md`：根因、改动、验证与边界
- `run.json`：结构化记录
- `evidence/`：截图、日志、会话摘要和回归结果
- `patches/`：可按序叠加的 QEMU 增量补丁

## 未覆盖项

- 本轮是模拟器模型修复验证，不把模拟结果当作新的真机验证。
- 真机完整 MotoNav 业务功能、BLE HID 配对、GPS/手机数据链路仍未逐项验收。
- 模拟器 UI 的完整交互路径未逐项验收；本轮确认启动页渲染与持续运行。
