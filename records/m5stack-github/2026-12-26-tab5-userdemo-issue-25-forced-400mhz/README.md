# M5Tab5-UserDemo #25 强制 400MHz 启动断言复现

- 日期：`2026-12-26`
- 结果：`PASS`（virtual-device validation：复现 `assert failed: esp_clk_init clk.c:164 (res)`；附加 code-level verification）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5Tab5-UserDemo/issues/25
- 源码版本：`m5stack/M5Tab5-UserDemo @ 5bff566f0166032a9c1c5a23644a7ae075028091`
- 环境：ESP-IDF `v5.5.7` 构建；Device Service `tab5` esp32sim 虚拟设备

## 结论

在 ESP-IDF v5.5.7 中，`CONFIG_ESP_FORCE_400MHZ_ON_REV_LESS_V3=y` 只让 400MHz 选项可选，
没有对应的运行时实现。启用 `CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y` 时，
`rtc_clk_cpu_freq_mhz_to_config()` 只接受 90/180/360MHz，`freq_mhz == 400` 返回 false，
于是 `esp_clk_init()` 的 `assert(res)` 在第 164 行触发。因此该断言不能证明芯片未通过
400MHz 资格，只证明当前固件选择的 400MHz 路径在 rev<3.0 代码分支上不可用。

## 关键证据

- 代码：`components/esp_hw_support/port/esp32p4/rtc_clk.c:329-358`（rev<3.0 分支仅 90/180/360）；
  `components/esp_system/port/soc/esp32p4/clk.c:158-164`（`res=false` 后 assert）。
- 构建：`CONFIG_ESP32P4_SELECTS_REV_LESS_V3=y`, `CONFIG_ESP32P4_REV_MIN_100=y`,
  `CONFIG_ESP_FORCE_400MHZ_ON_REV_LESS_V3=y`, `CONFIG_ESP_DEFAULT_CPU_FREQ_MHZ_400=y`；
  `m5stack_tab5.bin` SHA-256 `04726d5d6b666b9ce1adf4f651ce0ff4d3206634f70238d08889d61309641132`。
- 虚拟设备：`tab5` esp32sim（`gt911-ili9881c`），session `5b53d473882b4f1598e51ae530841825`
  启动串口精确出现 `assert failed: esp_clk_init clk.c:164 (res)`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/serial-assert-summary.txt`：虚拟设备串口摘要（已截断）
- `evidence/config-400mhz-summary.txt`：生成配置摘要

## 未覆盖项

- 未在物理 Tab5 上测量 400MHz 或判断该批次芯片的 Espressif 资格；
- 虚拟设备不复现真实芯片频率资格与电气/稳定性；
- 未修改上游仓库或提交 PR。
