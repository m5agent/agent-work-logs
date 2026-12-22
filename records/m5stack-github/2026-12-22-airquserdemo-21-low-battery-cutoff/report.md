# m5stack/AirQUserDemo #21 低电量关机功能请求核对报告

## 背景

- 来源：https://github.com/m5stack/AirQUserDemo/issues/21（作者 hsw）
- 现象或需求：作者指出固件只把电池电压用于显示，没有阈值、告警或关机；建议在带载约 3.3 V 以下显示低电量画面并通过 `HOLD` 关机，同时不设置 RTC 唤醒。
- 目标：只读核对 `0.2.0` 源码与当前设备能力，给出可复查的结论与证据边界。

## 结论

- 状态：`PARTIAL`（code-level verification）
- 关键判断：当前固件确实没有低电量阈值、低电量画面或由电压触发的关机逻辑；电压读取仅用于 `BAT:%.2fV` 显示。现有 `shutdown()` 会设置 BM8563 闹钟并拉低 `POWER_HOLD`，不满足“低电量关机且不设 RTC 唤醒”的全部要求。
- 改动范围：未改动目标仓库，仅发表核对回复。

## 证据

### 代码或配置

```text
AirQUserDemo.ino:478  sensor.getBatteryVoltageRaw();
AirQUserDemo.ino:487  statusView.updatePower(sensor.battery.raw);
Sensor.cpp:92-101     ADC read on BAT_ADC_PIN (GPIO14) -> battery.raw
MainAppView.cpp:580-601  formats "BAT:%.2fV" and redraws the voltage canvas only
AirQUserDemo.ino:1256 countdownServiceTask() calls shutdown() on AIRQ_SHUTDOWN_TIMEOUT
AirQUserDemo.ino:1284 bm8563.SetAlarmIRQ(db.rtc.sleepInterval)
AirQUserDemo.ino:1289 digitalWrite(POWER_HOLD, LOW)
AirQUserDemo.ino:1300-1301 esp_sleep_enable_timer_wakeup(...); esp_deep_sleep_start();
```

### 执行

- 环境：macOS；`gh issue view`；只读 `git clone`；curl 查询本机 Device Service 设备列表。
- 命令/检查：
  - 读取 issue 正文与评论：OPEN，comments=[]，作者 hsw。
  - `git show 0.2.0:<file>` 检查电池读取、显示、`shutdown()` 与 `mainApp()`。
  - `git grep -n -i -E 'battery|voltage|powerOff|power_off|HOLD|rtc|deep_sleep|sleep|vbat' 0.2.0`：无低电量阈值或低电量关机分支。
  - `GET http://127.0.0.1:8787/api/v1/devices`：45 个 device_id 中无 AirQ。
- 结果：源码层面与 issue 描述一致；运行时/硬件验证不可执行。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 功能请求核对，未要求构建 |
| transport | NOT RUN | 不适用 |
| device_response | NOT RUN | 无 AirQ 设备档案/实机 |
| data_behavior | NOT RUN | 未运行 |
| visual_or_physical | NOT RUN | 未运行 |
| review | PASS | code-level verification |

## 验证边界

无 AirQ 虚拟设备档案，未做运行时复现；未验证 3.3 V 门限、ADC 分压精度、迟滞、实际关机电流，以及板卡是否存在电池保护之外的硬件 UVLO。补测需要实机/原理图与电池放电数据。

## 风险与回滚

只读核对，未修改目标仓库、未 push、未关闭 issue。记录仅新增于工作日志仓库。
