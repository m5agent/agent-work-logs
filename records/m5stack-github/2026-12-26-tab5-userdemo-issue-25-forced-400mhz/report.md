# M5Tab5-UserDemo #25 强制 400MHz 启动断言复现报告

## 背景

作者在 Tab5（芯片 revision v1.3）上按前序结论启用 `Select ESP32-P4 revisions <3.0`、
Minimum Revision v1.0 和 `Force 400MHz on revision < 3.0 (EXPERIMENTAL)`，选择 400MHz 后
启动即报：

```text
assert failed: esp_clk_init clk.c:164 (res)
```

并询问这是否说明板子并非标称的 400MHz。

## 根因

ESP-IDF v5.5.7 的 `components/esp_system/port/soc/esp32p4/clk.c:158-164`：

```c
const uint32_t new_freq_mhz = CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ;
bool res = rtc_clk_cpu_freq_mhz_to_config(new_freq_mhz, &new_config);
assert(res);
```

`components/esp_hw_support/port/esp32p4/rtc_clk.c:329-358` 在
`CONFIG_ESP32P4_SELECTS_REV_LESS_V3` 分支只支持 XTAL 分频与 90/180/360MHz；没有 400MHz
分支，其他频率 `return false`。`Kconfig.cpu:1-10` 的
`ESP_FORCE_400MHZ_ON_REV_LESS_V3` 在 v5.5.7 全仓只出现在 Kconfig 中，没有运行时消费者。
因此该断言是配置/代码路径问题，不是芯片在时钟初始化时拒绝 400MHz 的硬件判定。

## 验证

- 在既有 Tab5 构建配置（rev<3.0、min v1.0、ESP-Hosted SPIRAM buffer、64B L2 line）上
  增加 `CONFIG_ESP_FORCE_400MHZ_ON_REV_LESS_V3=y` 与
  `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_400=y`，完整构建通过。
- 通过 Device Service 创建 `tab5` esp32sim 会话并烧录该镜像，串口复现
  `assert failed: esp_clk_init clk.c:164 (res)`（session `5b53d473882b4f1598e51ae530841825`）。
- 未在物理 Tab5 上运行；虚拟设备只验证固件执行路径，不验证芯片 400MHz 资格或稳定性。

## 结论边界

- 可确认：所给配置下 ESP-IDF v5.5.7 rev<3.0 分支会在 `esp_clk_init` 断言，无法启动。
- 不可确认：该 Tab5 芯片是否经 Espressif 400MHz 资格认证；仍需 M5Stack/Espressif 依据
  SKU/批次确认。
