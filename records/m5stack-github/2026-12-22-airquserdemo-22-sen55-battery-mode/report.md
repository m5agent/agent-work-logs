# AirQUserDemo #22 电池模式 SEN55 读数时序与 VOC 状态保持核对报告

## 背景

- 来源：https://github.com/m5stack/AirQUserDemo/issues/22（作者 hsw）
- 现象或需求：报告称电池（掉电）唤醒后 SEN55 复位并启动，但固件仅等待 SCD40 首帧（约 5 s）后即读取 SEN55，且不检查 data-ready；VOC 算法状态未保存/恢复（NOx 无保存命令），导致电池模式每次唤醒指数重新学习；USB 模式下 SEN55 保持供电不受影响。
- 目标：核对 `0.2.0` 源码是否与该描述一致，并确认本机能否做运行时验证。

## 结论

- 状态：`PARTIAL`（`code-level verification` 确认；硬件与虚拟设备 `NOT RUN`）
- 根因或关键判断：Issue 描述的代码行为与 `AirQUserDemo.ino`/`Sensor.cpp` 一致，详见 `evidence/verification.txt`。
- 改动范围：无代码改动，只读核对并回复 Issue。

## 证据

### 代码或配置

```text
tag 0.2.0 commit a2abd67f852b552949a02a40bb8711f2977f8a67
AirQUserDemo.ino:204-211 非 TIMER 唤醒打开 SEN55 电源轨
AirQUserDemo.ino:295-315 wakeup_reason != ESP_SLEEP_WAKEUP_TIMER 时 deviceReset + startMeasurement
AirQUserDemo.ino:318-326 仅轮询 SCD4x getDataReadyFlag，无 SEN55 等待
AirQUserDemo.ino:447,474-478 mainApp refresh 初始 true，立即读取 SEN55
Sensor.cpp:41-57 getSEN55MeasurementResult 直接 readMeasuredValues，无 data-ready/平均
NVS 仅 OK/NG/sleep_timestamp；无 VOC 状态 get/set 调用
```

### 执行

- 环境：本机源码核对；Device Service `GET /api/v1/devices` 检查
- 命令：
  - `gh issue view 22 --repo m5stack/AirQUserDemo --json ...`
  - `git clone m5stack/AirQUserDemo`，核对 tag `0.2.0` 与 `main`
  - `git show 0.2.0:...` 行号与关键字检索
  - `curl -s http://127.0.0.1:8787/api/v1/devices`
- 结果：代码行为与 Issue 一致；设备列表 45 个 profile 中无 AirQ、无 SEN55/SCD40 外设模型。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 未构建固件（无需修改，仅核对源码） |
| transport | NOT RUN | 无 AirQ 设备/虚拟设备可采集 I2C/串口 |
| device_response | NOT RUN | 无 SEN55/SCD40 外设模型 |
| data_behavior | NOT RUN | 未运行固件 |
| visual_or_physical | NOT RUN | 无实机或虚拟设备 |
| review | PASS | 源码行号与关键字核对完成，证据见 `evidence/verification.txt` |

## 验证边界

- 未做硬件验证：本机无 AirQ 实机，无法测量电池模式下 SEN55 建立时间与 VOC/NOx 表现。
- 未做虚拟设备验证：Device Service 现有 45 个 profile 无 AirQ 机型 profile，也无 SEN55/SCD40 模型；无法导入固件或最小示例。
- Sensirion 应用笔记与数据手册原文数值未复验，仅核对固件源码实现。

## 风险与回滚

无代码改动、无设备操作、无不可逆动作。仅新增工作记录并对公开 Issue 发布一条英文回复。
