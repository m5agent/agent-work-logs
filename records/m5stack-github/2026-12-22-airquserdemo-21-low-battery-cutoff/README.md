# m5stack/AirQUserDemo #21：低电量关机功能请求核对

- 日期：`2026-12-22`
- 结果：`PARTIAL`（code-level verification：源码确认当前无低电量阈值/告警/关机；运行时、硬件 UVLO 与阈值标定 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/AirQUserDemo/issues/21（作者 hsw，open，此前无评论）
- 源码版本：`m5stack/AirQUserDemo` tag `0.2.0` @ `a2abd67f852b552949a02a40bb8711f2977f8a67`；`main` @ `a76f76a7` 相对 `0.2.0` 仅新增 CI workflow
- 环境：macOS；GitHub API；只读 clone 源码检查；Device Service 设备列表查询

## 结论

源码确认作者的描述成立：`0.2.0` 中电池电压仅经 `Sensor::getBatteryVoltageRaw()` 读取后在 `StatusView::updatePower()` 显示为 `BAT:xx.xxV`，没有低电量阈值、低电量提示画面或按电量触发的关机分支。现有 `shutdown()` 只在 MAIN 模式超时后由 `countdownServiceTask()` 调用，并且除非 `db.factoryState == false`，会先设置 BM8563 闹钟再拉低 `POWER_HOLD`，因此若要实现“低电量关机且不设 RTC 唤醒”需要单独路径或参数。

限制：Device Service 当前 45 个设备档案中没有 AirQ 型号，无法做虚拟设备运行时验证；无 AirQ 原理图或实机证据，无法确认 3.3 V 阈值、电压分压精度、机身是否存在 cell protection 以外的 UVLO。

## 关键证据

- 显示路径：`AirQUserDemo.ino:478,487` → `Sensor.cpp:92-101` → `MainAppView.cpp:580-601`。
- 关机路径：`AirQUserDemo.ino:1256`（超时触发）、`1269-1301`（`SetAlarmIRQ`、`digitalWrite(POWER_HOLD, LOW)`、deep sleep）。
- 代码检索未发现低电压分支或低电量提示画面。
- Device Service `GET /api/v1/devices` 返回 45 个 device_id，其中无 AirQ。
- 详见 `evidence/verification.txt`。

## 文件

- `report.md`：完整核对报告
- `run.json`：结构化记录
- `evidence/verification.txt`：源码位置与设备列表核对记录
- `patches/`：不适用（功能请求核对，未改代码）
- `code/`：不适用（未构建/运行）

## 未覆盖项

- 虚拟设备验证 / 实机验证：`NOT RUN`，无 AirQ 设备档案与实机，且无硬件 UVLO/阈值标定证据。
- 3.3 V 阈值与迟滞策略：未验证，需电池特性与硬件设计数据。
- 是否采纳该功能建议：由仓库维护者决定。
