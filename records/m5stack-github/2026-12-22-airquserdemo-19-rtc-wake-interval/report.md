# AirQUserDemo #19 RTC 唤醒间隔截断与计数回绕核对报告

## 背景

- 来源：https://github.com/m5stack/AirQUserDemo/issues/19（作者 hsw，英文）
- 现象：作者指出电池模式下 `shutdown()` 调用 `I2C_BM8563::SetAlarmIRQ(sleepInterval)`
  忽略返回值，而 `I2C_BM8563` 1.0.4 对超过 255 s 的间隔按整分钟写入 8 位计数，导致截断与回绕；
  Web UI 仅对 >86400 s 显示提示（且有 `84600s` 拼写错误）仍保存配置；`getDeviceWakeupType()`
  的 ±3 s 判定因此会误分类 RTC 唤醒。
- 目标：只读核对 `0.2.0` 源码与 `I2C_BM8563` 1.0.4 实现，在可用的虚拟设备上复现 BM8563
  寄存器写入与返回值；不修改目标仓库、不关闭 Issue。

## 结论

- 状态：`PARTIAL`（虚拟设备验证 BM8563 编码路径 + 固件/UI 源码级核对；AirQ 实机与 AirQ 固件
  虚拟设备 `NOT RUN`）
- 关键判断：Issue 全部要点成立。
  - `I2C_BM8563` 1.0.4 `SetAlarmIRQ(int)`：`afterSeconds > 255` 时 `div=60`、`type=0x83`，
    执行 `afterSeconds = (afterSeconds / div) & 0xFF` 并返回 `afterSeconds * div`。
  - 实测（虚拟 core2 + 同版本库）：255 -> 255，256 -> 240，330 -> 300，15359 -> 15300，
    15360 -> 0，86400 -> 9600；寄存器 0x0E 在 >255 时为 0x83，0x0F 为截断后的分钟数。
  - `AirQUserDemo.ino:1284` 丢弃返回值；`:1205` 用完整 `sleepInterval` 做 ±3 s 判定。
  - `WifiConfigView.vue:269-276` 仅警告超过 86400 并仍写入 `sleep_interval`，`:141-150`
    `handleConnect()` 未检查 `intervalTip`；`AppWeb.cpp:425-428` 与 `DataBase.cpp:147-148`
    无范围校验。
- 改动范围：未修改目标仓库；仅发表一条英文 Issue 回复。

## 证据

### 代码与配置

```text
tag 0.2.0 commit a2abd67f852b552949a02a40bb8711f2977f8a67
platformio.ini                     tanakamasayuki/I2C BM8563 RTC@^1.0.4
AirQUserDemo.ino:1282-1285         clearIRQ(); SetAlarmIRQ(db.rtc.sleepInterval);（返回值忽略）
AirQUserDemo.ino:1205              abs(bm8563ToTime(bm8563) - seconds - db.rtc.sleepInterval) < 3
AirQUserDemo.ino:1300              USB 路径 esp_sleep_enable_timer_wakeup(sleepInterval * 1000000)
WifiConfigView.vue:264-276         输入校验与提示；>86400 提示 "is over than 84600s (24h)" 后仍赋值
WifiConfigView.vue:141-150         handleConnect() 直接调用 handlePostConfig()
WifiConfigView.vue:233             handlePostConfig() POST /api/v1/config
AppWeb.cpp:425-428                 sleep_interval 直接写入 db.rtc.sleepInterval
DataBase.cpp:147-148               loadFromFile() 直接读取 sleep_interval
```

### 执行

- 环境：macOS；`arduino-cli`（`m5stack:esp32:m5stack_core2`）；Device Service 设备列表与
  core2（esp32sim，BM8563 模型）会话。
- 命令/步骤：
  1. 只读 clone tag `0.2.0`，核对上述源码位置与 `I2C_BM8563` 1.0.4 `SetAlarmIRQ` 实现。
  2. 查询 Device Service 设备列表：45 个 profile，无 AirQ；core2 profile 含 `rtc:bm8563`。
  3. 编写最小探针 `code/bm8563_probe/bm8563_probe.ino`，链接上游 `I2C_BM8563` 1.0.4，
     对 30/255/256/300/330/600/15359/15360/15361/86400/900 秒调用 `SetAlarmIRQ` 并读取
     0x0E/0x0F 寄存器，输出到串口。
  4. 上传 16 MiB merged 镜像（SHA256 `e932b20906632e401ceffdbb6b1f29fe2a1cedf69d920424754b7443c32660f5`），
     创建 core2 会话 `de57862194fb46b0aa29d8c4001aa62b`，采集到 `BM8563_PROBE_DONE` 后停止
     并保留历史。
- 结果：`evidence/probe_serial.txt`（串口输出）与 `evidence/verification.txt`（核对汇总）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | arduino-cli 成功构建 core2 探针 merged 镜像（非 AirQ 固件） |
| transport | PASS | 虚拟 core2 上 I2C_BM8563 1.0.4 通过 I2C 写入 BM8563 模型 |
| device_response | PASS | 0x0E/0x0F 读回值与写入值一致 |
| data_behavior | PASS | SetAlarmIRQ 返回值与寄存器值复现截断/回绕（330->300，15360->0，86400->9600） |
| visual_or_physical | NOT RUN | 无 AirQ 实机，未测真实唤醒时间 |
| review | PASS | AirQ 固件调用点、UI 与服务器配置保存路径源码核对完成 |

## 验证边界

- 未使用 AirQ 虚拟设备验证的原因：Device Service 当前 45 个 device_id 中没有 AirQ profile，
  AirQ 固件未在虚拟设备运行；使用 core2 替代设备验证的是同一 `I2C_BM8563` 1.0.4 库与 I2C
  寄存器路径，不覆盖 AirQ 板级传感器、供电与唤醒链路。
- 硬件验证 `NOT RUN`：无 AirQ 实机；电池模式真实唤醒时间未测量。
- Web UI 仅在源码级确认提示与保存逻辑，未在浏览器中执行完整交互流程。

## 风险与回滚

只读核对与虚拟设备临时会话；未修改目标仓库、未 push 上游、未关闭 Issue；虚拟设备会话已停止并
保留历史。记录仅新增工作日志文件并发布。
