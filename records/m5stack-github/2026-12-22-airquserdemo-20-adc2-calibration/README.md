# AirQUserDemo #20 电池电压 ADC2 校准单元错配与 Wi-Fi 读取失败核对

- 日期：`2026-12-22`
- 结果：`PARTIAL`（code-level verification；虚拟设备与实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/AirQUserDemo/issues/20
- 源码版本：`m5stack/AirQUserDemo @ a2abd67f852b552949a02a40bb8711f2977f8a67`（tag `0.2.0`）；核对时 `main` 为 `a76f76a72fa107519c81606b77048754a91b7ce6`，与 `0.2.0` 仅差 `.github/workflows/wecom-digest-forward.yml`
- 环境：本机源码核对；Device Service 实时设备列表无 AirQ 机型 profile

## 结论

Issue 的两项判断在 `0.2.0` 源码与 `arduino-esp32 2.0.14` / `ESP-IDF 4.4.7` 实现上均成立，确认为 `code-level verification`，未做运行时复现：

1. `Sensor.cpp:92-102` 以 `ADC_UNIT_1` 做 `esp_adc_cal_characterize()`，却转换 `analogRead(BAT_ADC_PIN)`；`config.h:15` 定义 `BAT_ADC_PIN 14`，ESP32-S3 上 GPIO14 为 `ADC2_CHANNEL_3`。ESP-IDF 4.4.7 的 S3 ADC 校准按 `adc_num` 选取 eFuse 参考点与误差系数（`default_vref` 在 S3 被忽略），因此用 ADC1 特征换算 ADC2 原始值不正确。
2. `setup()` 以 `WIFI_AP_STA` 启动 Wi-Fi（`AirQUserDemo.ino:249,985-996`），电池读取在 `mainApp()` 刷新路径（`AirQUserDemo.ino:478`）执行。`arduino-esp32 2.0.14` 的 `analogRead()` 对 ADC2 引脚调用 `adc2_get_raw()`，Wi-Fi 占用 SARADC2 时返回 `ESP_ERR_TIMEOUT`，随后返回 raw `0`；固件未检测失败，直接把 raw 0 交给 `esp_adc_cal_raw_to_voltage()` 并显示（`MainAppView.cpp:580-601`）。

修复方向与作者建议一致：改用 `analogReadMilliVolts(14)` 或按 `ADC_UNIT_2` 特征化，并处理 ADC2 读取失败。需注意在 `arduino-esp32 2.0.14` 中 `analogReadMilliVolts()` 内部仍调用 `__analogRead()`，失败时不向调用方暴露错误码，因此仍需显式做失败检测（例如直接检查 `adc2_get_raw()` 返回码，或对读数做合理性检查并保留上次有效值）。

## 关键证据

- 源码核对：`evidence/verification.txt`
- 引用版本：tag `0.2.0` commit `a2abd67f852b552949a02a40bb8711f2977f8a67`
- 上游实现：`arduino-esp32 2.0.14` 的 `esp32-hal-adc.c`/`esp32-hal-gpio.c`，`ESP-IDF 4.4.7` 的 `adc_common.c`/`esp_adc_cal/esp32s3/esp_adc_cal.c`，`M5Unified` 的 `Power_Class.inl`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/verification.txt`：逐行源码证据、上游行为证据与设备 profile 检查结果
- `patches/`：无（未做代码改动）
- `code/`：无（源码级核对）

## 未覆盖项

- 未做硬件验证：本机无 AirQ 实机，无法读取实机 eFuse 校准值或实测两种校准的电压偏差，也无法验证 Wi-Fi 开启时板端电池读数。
- 未做虚拟设备验证：Device Service `GET /api/v1/devices` 返回的 45 个 profile 中没有 AirQ 机型 profile，也没有该板的电池 ADC/Wi-Fi 仲裁模型；无法导入该固件或最小示例复现。
- 未构建固件（仅只读源码核对，无需修改）。
