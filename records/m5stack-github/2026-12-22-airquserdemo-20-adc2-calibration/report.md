# AirQUserDemo #20 电池电压 ADC2 校准单元错配与 Wi-Fi 读取失败核对报告

## 背景

- 来源：https://github.com/m5stack/AirQUserDemo/issues/20（作者 hsw）
- 现象或需求：报告称 `Sensor::getBatteryVoltageRaw()` 用 `esp_adc_cal_characterize(ADC_UNIT_1, ...)` 校准 `analogRead(14)`，但 ESP32-S3 的 GPIO14 属于 ADC2 channel 3；且 Wi-Fi 活跃时 ADC2 读取可能失败，`arduino-esp32 2.0.x` 会返回 0。建议改用 `analogReadMilliVolts(14)` 或按 `ADC_UNIT_2` 校准，并处理读取失败。
- 目标：核对 tag `0.2.0` 源码与相关上游实现是否支持该描述，并确认本机是否存在运行时验证路径。

## 结论

- 状态：`PARTIAL`（`code-level verification` 确认；硬件与虚拟设备 `NOT RUN`）
- 根因或关键判断：
  1. **校准单元错配成立**。`Sensor.cpp:92-102` 固定用 `ADC_UNIT_1`、`ADC_ATTEN_DB_11`、`ADC_WIDTH_BIT_12`、`1100` 做特征化并以它换算 `analogRead(BAT_ADC_PIN)`。`config.h:15` 定义 `BAT_ADC_PIN 14`。ESP32-S3 的 `adc_channel.h` 定义 `ADC2_GPIO14_CHANNEL 3`；`arduino-esp32 2.0.14` 的 `digitalPinToAnalogChannel(14)` 返回 ADC2 对应通道（`10 + 3`），`__analogRead()` 走 `adc2_get_raw()`。`ESP-IDF 4.4.7` 的 ESP32-S3 `esp_adc_cal.c` 按 `adc_num` 从 eFuse 读取参考点（`esp_efuse_rtc_calib_get_cal_voltage(version, (adc_num == ADC_UNIT_1) ? 0 : 1, ...)`），并选择 `adc1_error_coef_atten`/`adc2_error_coef_atten` 与对应 sign；`esp_adc_cal_characterize()` 在 S3 上忽略 `default_vref`。因此用 ADC1 特征转换 ADC2 原始值会得到不准确的电压。
  2. **Wi-Fi 下 ADC2 读取失败未处理成立**。`setup()` 调用 `wifiAPSTASetup()`（`AirQUserDemo.ino:249`），其中 `WiFi.mode(WIFI_AP_STA)` 并 `WiFi.begin()`（`AirQUserDemo.ino:985-996`），Wi-Fi 自启动即保持运行。`mainApp()` 刷新路径（`AirQUserDemo.ino:473-478`）调用 `getBatteryVoltageRaw()`。`ESP-IDF 4.4.7` 的 `adc2_get_raw()` 在 `SARADC2_TRY_ACQUIRE()` 失败（注释 `wifi using`）时返回 `ESP_ERR_TIMEOUT`；`arduino-esp32 2.0.14` 的 `__analogRead()` 将失败分支的 `value` 保持为 0 并返回 `0`，仅打印日志。固件没有检测失败，直接把 raw 0 交给 `esp_adc_cal_raw_to_voltage()`，再由 `StatusView::updatePower()`（`MainAppView.cpp:580-601`）按 `voltage/1000*2` 显示并上限钳到 4.2 V，读数无效。
- 修复建议：方向与作者一致（`analogReadMilliVolts(14)` 或按 `ADC_UNIT_2` 特征化，并处理失败）。补充说明：`arduino-esp32 2.0.14` 的 `__analogReadMilliVolts()` 内部仍调用 `__analogRead()`（该文件第 218 行），ADC2 失败时同样拿不到错误码；若要保持失败可见，需要直接检查 `adc2_get_raw()` 返回码，或在 Arduino API 之上配合结果合理性校验/重试/保留上次有效值。
- 改动范围：无代码改动，只读核对并回复 Issue。

## 证据

### 代码或配置

```text
tag 0.2.0 commit a2abd67f852b552949a02a40bb8711f2977f8a67
config.h:15                   BAT_ADC_PIN 14
Sensor.cpp:92-102             esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 1100, ...)
                              battery.raw = esp_adc_cal_raw_to_voltage(analogRead(BAT_ADC_PIN), ...)
AirQUserDemo.ino:249,978-1005 setup 中 wifiAPSTASetup()，WIFI_AP_STA + WiFi.begin()
AirQUserDemo.ino:473-478      mainApp refresh 中调用 getBatteryVoltageRaw()
MainAppView.cpp:580-601       updatePower: v = voltage/1000*2，上限 4.2V
```

### 上游实现依据

```text
arduino-esp32 2.0.14 cores/esp32/esp32-hal-adc.c
  152-179  __analogRead(): ADC2 走 adc2_get_raw()，失败（含 ESP_ERR_TIMEOUT = Wi-Fi 占用）时
           保留 value = 0 并返回 mapResolution(0)
  181-236  __analogReadMilliVolts(): 按 pin 所属 unit 调用 esp_adc_cal_characterize(unit, ...),
           但内部调用 __analogRead()，未向调用方返回错误码
arduino-esp32 2.0.14 cores/esp32/esp32-hal-gpio.c:48-62
  digitalPinToAnalogChannel(): 遍历 adc_channel_io_map，GPIO14 在 S3 映射到 ADC2 通道
ESP-IDF 4.4.7 components/driver/adc_common.c:531-553
  adc2_get_raw(): SARADC2_TRY_ACQUIRE() 失败（wifi using）返回 ESP_ERR_TIMEOUT
ESP-IDF 4.4.7 components/esp_adc_cal/esp32s3/esp_adc_cal.c
  85-100   get_reference_point(): 按 adc_num 选择 0/1 取 eFuse 校准参考点
  126-156  esp_adc_cal_characterize(): (void) default_vref；按 adc_num 生成特征
  174-183  误差修正按 adc_num 选择 ADC1/ADC2 系数与符号
components/soc/esp32s3/include/soc/adc_channel.h:48
  ADC2_GPIO14_CHANNEL 3
M5Unified 0.3.1 (fb20bf98cf73416bf15e004cd4b2237972900f7d)
  src/utility/Power_Class.inl:1011-1017  board_M5AirQ: _batAdcCh = ADC2_GPIO14_CHANNEL,
                                          _batAdcUnit = 2, _batAdcPin = 14
  src/utility/Power_Class.inl:3039-3041 Arduino >= 2.0.0 时用 analogReadMilliVolts(_batAdcPin)
```

### 执行

- 环境：本机源码核对；Device Service `GET /api/v1/devices` 检查
- 命令：
  - `gh issue view 20 --repo m5stack/AirQUserDemo --json ...`
  - `git clone https://github.com/m5stack/AirQUserDemo.git`，核对 tag `0.2.0` 与 `main`
  - 检查 `m5stack/M5Unified`、`espressif/arduino-esp32@2.0.14`、`espressif/esp-idf@v4.4.7` 对应源码
  - 查询本机 Device Service `GET /api/v1/devices` 设备列表
- 结果：Issue 描述与源码/上游实现一致；Device Service 实时列表 45 个 profile 中无 AirQ 机型 profile。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 未构建固件（无需修改，仅核对源码与上游实现） |
| transport | NOT RUN | 无 AirQ 设备/虚拟设备可采集 ADC 或串口 |
| device_response | NOT RUN | 无 AirQ profile 与电池 ADC/Wi-Fi 仲裁模型 |
| data_behavior | NOT RUN | 未运行固件，无法对比 ADC1/ADC2 校准读数 |
| visual_or_physical | NOT RUN | 无实机或虚拟设备，未观察电池电压显示 |
| review | PASS | 源码行号与上游实现核对完成，证据见 `evidence/verification.txt` |

## 验证边界

- 未做硬件验证：本机无 AirQ 实机，无法读取实机 eFuse 校准值、测量 ADC1 校准用于 ADC2 的实际电压偏差，或实测 Wi-Fi 开启时板端电池读数。
- 未做虚拟设备验证：Device Service 现有 45 个 profile 无 AirQ 机型 profile，也无该板电池 ADC / Wi-Fi 仲裁模型；无法导入固件或最小示例复现。
- 仅核对源码与上游库实现，未构建固件、未修改源码。
- `arduino-esp32 2.0.14` 与原 issue 所指 `2.0.x` 针对 2.0.14 核实；未测试其他 2.0.x 小版本。

## 风险与回滚

无代码改动、无设备操作、无不可逆动作。仅新增工作记录并对公开 Issue 发布一条英文回复。
