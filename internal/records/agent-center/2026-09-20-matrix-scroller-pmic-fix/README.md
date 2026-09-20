# matrix 滚动字固件修复：补上 PMIC 初始化（屏幕点亮并滚字）

- 日期：`2026-09-20`
- 结果：`PASS`（修复已烧录并经串口与相机验证）
- 工作类型：`code_change` + `hardware_test`
- 问题来源：工程师要求修复"DUT 能启动但点阵不亮"
- 环境：设备控制面（P4 治具）+ ESP32-C61 matrix DUT；ESP-IDF v5.5.5

## 结论

根因：固件自写 I2C 驱动只初始化 IOE1/TM1680，**没有初始化板级 PMIC（M5Stack M5PM1 @0x6E）**，
导致 IOE1 上电后不应答（`IOE1 revision read failed: ESP_ERR_INVALID_STATE`），显示初始化失败、点阵不亮。

修复：改用官方组件 `m5stack/m5pm1` + `m5stack/m5ioe1`（公开 registry），按官方顺序
**先 PMIC → 再 IOE → 再 TM1680**，I2C 提升到 400 kHz；引脚索引保持原值（核对 `M5IOE1.h` 后确认
`M5IOE1_PIN_4/PIN_5/PIN_2` 就是 3/4/1，之前的"差 1"判断作废）。

验证（真断电上电）：

```text
M5PM1 initialized at address 0x6E (I2C: 400000 Hz)
M5IOE1 initialized at address 0x4F  (Device UID 0xF83B, FW Version 57(W))
DISPLAY_READY ioe1_ver=0x57 brightness=9
TEXT_SCROLL_READY text="Maker Faire Porto 2026" scale=2
TEXT_SCROLL_VISIBLE x=0
TEXT_SCROLL_FRAME frame=16 x=0 ...
```

相机抓帧确认：16x16 点阵点亮并滚动显示字符。

## 关键证据

- `evidence/serial-after-fix.txt`：修复后启动日志（PMIC→IOE→DISPLAY_READY→TEXT_SCROLL_VISIBLE→持续滚帧）。
- `evidence/firmware-change.txt`：根因、改动清单、产物 SHA-256。

## 未覆盖项

- **平台缺陷仍在**：烧录后的"自动重启"依旧不生效，验证必须真断电上电（已在前一份记录中定位，需修 P4 治具/控制面）。
- 相机画面未随记录归档（避免引入夹具环境无关信息）；需要时可从设备控制面取回。
- GitLab 交付与"最终交付链接"仍未进行。
