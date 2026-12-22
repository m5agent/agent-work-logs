# m5stack/AirQUserDemo #18 USB deep-sleep 定时器溢出核对报告

## 背景

- 来源：https://github.com/m5stack/AirQUserDemo/issues/18（作者 hsw）
- 现象：作者通过代码阅读指出 `shutdown()` 的 USB 路径用 32 位 `int` 计算
  `db.rtc.sleepInterval * 1000000`，睡眠间隔大于 2147 s（包括 Web UI 的 `60min` 预设 3600 s）
  时溢出，转换成 `uint64_t` 后定时唤醒实际不会发生。
- 目标：只读核对 `0.2.0` 源码、确认预设与配置范围、确认函数签名，并在主机上复现算术结果；
  不修改目标仓库、不关闭 Issue。

## 结论

- 状态：`PARTIAL`（`code-level verification` + `host-level test`；硬件与虚拟设备 `NOT RUN`）
- 关键判断：Issue 描述成立。`DataBase.hpp:22` 将 `rtc.sleepInterval` 定义为 `int`；
  `AirQUserDemo.ino:1300` 的 `db.rtc.sleepInterval * 1000000` 在转换为 `uint64_t` 之前先按
  32 位有符号 `int` 求值。`3600` 秒预设溢出为 `-694,967,296`，广播为
  `uint64_t` 后为 `18,446,744,073,014,584,320` us（约 584,542 年）。
- 可达路径：`countdownServiceTask()` 在 MAIN 模式超时后调用 `shutdown()`
  （`AirQUserDemo.ino:1252-1257`），`shutdown()` 在检测到 USB 供电后走
  `esp_sleep_enable_timer_wakeup(...)` + `esp_deep_sleep_start()`（`1269-1301`）。
- 建议修复：`esp_sleep_enable_timer_wakeup((uint64_t)db.rtc.sleepInterval * 1000000ULL);`。
  Web UI `60min` 预设位于 `airQConfig/src/views/WifiConfigView.vue:42`，自定义值在
  `:269` 允许到 86400 s；服务端 `AppWeb.cpp:426-427` 直接写入 `int`，没有范围限制。
- 改动范围：未修改目标仓库，仅发表一条英文 Issue 回复。

## 证据

### 代码与配置

```text
tag 0.2.0 commit a2abd67f852b552949a02a40bb8711f2977f8a67
DataBase.hpp:22                  int sleepInterval;
AirQUserDemo.ino:1252-1257       MAIN 模式超时调用 shutdown()
AirQUserDemo.ino:1269-1301       shutdown() USB 路径 deep sleep
AirQUserDemo.ino:1300            esp_sleep_enable_timer_wakeup(db.rtc.sleepInterval * 1000000);
airQConfig/src/views/WifiConfigView.vue:35-43  intervals（含 60min=3600）
airQConfig/src/views/WifiConfigView.vue:269    输入大于 86400 时提示超限
AppWeb.cpp:426-427               /api/v1/config 直接赋值 sleep_interval
arduino-esp32 2.0.14 esp_sleep.h:136
    esp_err_t esp_sleep_enable_timer_wakeup(uint64_t time_in_us);
```

### 执行

- 环境：macOS；`gh issue view`；只读 `git clone`；`clang++ -O2 -fsanitize=undefined`；
  本机 Device Service 设备列表查询。
- 命令/检查：
  - `gh issue view 18 --repo m5stack/AirQUserDemo --json ...`：Issue OPEN，作者 hsw，无评论。
  - `git clone --branch 0.2.0` 并核对 `0.2.0` 与 `main` 差异（仅 CI workflow）。
  - `grep`/行号核对上述源码位置。
  - 拉取 `espressif/arduino-esp32` 2.0.14 的 `esp_sleep.h` 确认参数类型为 `uint64_t`。
  - host 复现程序 `code/overflow_check.cpp`：`2147` 无溢出，`3600` 触发 UBSan 有符号溢出。
  - 查询 Device Service `GET /api/v1/devices`：45 个 device_id 中无 AirQ profile。
- 结果：`evidence/verification.txt`、`evidence/host_overflow_check.txt`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 未构建固件 |
| transport | NOT RUN | 无 AirQ 设备或虚拟设备 |
| device_response | NOT RUN | 无 AirQ 设备或虚拟设备 |
| data_behavior | NOT RUN | 无 AirQ 设备或虚拟设备 |
| visual_or_physical | NOT RUN | 无实机 |
| host-level arithmetic | PASS | UBSan 复现 `3600 * 1000000` 有符号溢出并给出广播值 |
| review | PASS | 源码行号、预设与函数签名核对完成 |

## 验证边界

- 未使用虚拟设备验证的原因：Device Service 当前 45 个设备 profile 中没有 AirQ，
  AirQ 所需 BM8563 RTC、SEN5X/SCD4x 传感器、USB 供电检测与 deep-sleep 唤醒路径也不在现有
  虚拟设备模型中，无法导入固件或构建最小示例复现。
- 实机验证 `NOT RUN`：无 AirQ 实机，未实测 deep-sleep 唤醒时间。
- 仅在 host 上用相同 C++ 表达式验证溢出与类型转换；不是 ESP32-S3 固件运行结果。

## 风险与回滚

只读核对，无代码改动、无设备操作、无不可逆动作。仅新增工作记录并发表一条英文 Issue 回复。

