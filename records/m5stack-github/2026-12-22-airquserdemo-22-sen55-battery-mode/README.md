# AirQUserDemo #22 电池模式 SEN55 读数时序与 VOC 状态保持核对

- 日期：`2026-12-22`
- 结果：`PARTIAL`（code-level verification；虚拟设备与实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/AirQUserDemo/issues/22
- 源码版本：`m5stack/AirQUserDemo @ a2abd67f852b552949a02a40bb8711f2977f8a67`（tag `0.2.0`）；核对时 `main` 为 `a76f76a72fa107519c81606b77048754a91b7ce6`，与 `0.2.0` 仅差 `.github/workflows/wecom-digest-forward.yml`
- 环境：本机源码核对；Device Service 当前无 AirQ 设备 profile 与 SEN55/SCD40 外设模型

## 结论

Issue 描述的代码行为在 `0.2.0` 上成立，确认为 `code-level verification`，未做运行时复现：

1. 电池掉电唤醒路径进入 `wakeup_reason != ESP_SLEEP_WAKEUP_TIMER` 分支，对 SEN55 执行 `deviceReset()` 和 `startMeasurement()`（`AirQUserDemo.ino:295-315`）。
2. `setup()` 只等待 SCD40 首帧数据就绪（约 5 s，`AirQUserDemo.ino:318-326`），没有等待 SEN55 稳定或检查 SEN55 data-ready；进入 `mainApp()` 后 `refresh` 初始为 `true`，立即调用 `getSEN55MeasurementResult()`（`AirQUserDemo.ino:447,474-478`）。
3. `getSEN55MeasurementResult()` 直接 `readMeasuredValues()`，无 data-ready 检查、无多次平均（`Sensor.cpp:41-57`）。
4. 固件没有保存/恢复 VOC 算法状态的代码路径（无 `getVocAlgorithmState`/`setVocAlgorithmState`/`0x6181` 调用）；NVS 仅使用 `OK`、`NG`、`sleep_timestamp` 三个键；且唤醒时的 `deviceReset()` 会重置 SEN55 算法状态。NOx 不具备状态保存命令。

因此该 Issue 指出的两个问题（电池模式上电约 5 s 即读 PM/VOC/NOx、每次唤醒 VOC/NOx 重新学习）在源码层面确认存在。建议方向（等待约 30 s 并平均、跨唤醒持久化 VOC 状态、或文档说明电池模式下 VOC/NOx 限制）属产品/固件取舍，本记录不代作者提交修复。

## 关键证据

- 源码核对：`evidence/verification.txt`
- 引用版本：tag `0.2.0` commit `a2abd67f852b552949a02a40bb8711f2977f8a67`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/verification.txt`：逐行源码证据与模拟器 profile 检查结果
- `patches/`：无（未做代码改动）
- `code/`：无（源码级核对）

## 未覆盖项

- 未做硬件验证：本机无 AirQ 实机，无法测量电池模式下 SEN55 实际读数建立时间与 VOC/NOx 指数表现。
- 未做虚拟设备验证：Device Service 当前 45 个 profile 中没有 AirQ 机型 profile，也没有 SEN55/SCD40 外设模型；无法导入该固件或最小示例采集串口/画面。
- 未核对 Sensirion 应用笔记原文细节，Issue 中引用的数值与数据手册限值未在本次核对中复验。
