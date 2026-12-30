# M5Unified getBatteryLevel 分段线性曲线评审

## 背景

Issue #482 报告 `Power_Class::getBatteryLevel()` 公共电压换算使用 `(mv - 3300) * 100 / (4150 - 3350)`，说明的取值范围（3300–4100 mV）与除数（800）不一致。PR #483 将其替换为四点整数分段线性表，并补充 `getBatteryLevel()` 的返回值和 PMIC 行为文档。

## 核对方法

- 固定 base `1ec39168364350a1dd2b16e3773e323c6df7e30c` 与 PR head `8d8c83d3c3a3c9a51cea6dd6263aaace3471484f`，分别建立独立 worktree。
- Host 测试：从 `src/utility/Power_Class.inl` 原样提取换算块（`code/head_conv.inc`、`code/base_conv.inc`），用 `clang++ -std=c++11 -Wall -Wextra -Werror` 编译 `code/test_curve.cpp`，检查节点、边界、特殊浮点值，并在 -1000..5000 mV 以 0.5 mV 步进检查单调性和 0..100 范围。
- 虚拟设备：构建最小 M5Unified 探针（esp32s3，ESP-IDF 6.1，8MB flash），循环打印 `M5.Power.getBatteryVoltage()` 与 `M5.Power.getBatteryLevel()`。在 StopWatch（esp32sim，M5PM1）会话中通过 QOM `/machine/m5pm1` 的 `vbat-mv` 注入 3200–4200 mV，读取串口行。head 与 base 分别构建并注入同一组电压。
- 合并镜像：`esptool merge-bin --chip esp32s3 --flash-mode dio --flash-size 8MB --flash-freq 80m`，bootloader 偏移 0x0、分区表 0x8000、应用 0x10000。

## 结果

Host 测试：

- head 节点输出 3300→0、3500→10、3600→20、4100→100；3400→5、3450→7、3499→9、3550→15、3588→18、3700→36、3800→52、3900→68、4000→84、4099→99，均与 PR 表格一致。
- head 特殊值：`NaN`→0、`-Inf`→0、`+Inf`→100；base 为 `NaN`→100、`-Inf`→100、`+Inf`→100。
- -1000..5000 mV 每 0.5 mV 共 12001 点：head/base 均无单调性失败、无越界（base 的 NaN 行为不计入浮点扫描）。

虚拟 StopWatch（M5PM1 公共换算路径）：

| 注入 mV | base 返回值 | head 返回值 |
|---:|---:|---:|
| 3200 | 0 | 0 |
| 3300 | 0 | 0 |
| 3400 | 12 | 5 |
| 3450 | 18 | 7 |
| 3499 | 24 | 9 |
| 3500 | 25 | 10 |
| 3550 | 31 | 15 |
| 3588 | 36 | 18 |
| 3600 | 37 | 20 |
| 3650 | 43 | 28 |
| 3700 | 50 | 36 |
| 3800 | 62 | 52 |
| 3900 | 75 | 68 |
| 4000 | 87 | 84 |
| 4099 | 99 | 99 |
| 4100 | 100 | 100 |
| 4150 | 100 | 100 |
| 4200 | 100 | 100 |

head 探针固件 merged SHA256：`b3873eba5504169e298e5efb3b1b7089e117ff3cad72cee826045b72fe606648`（525168 字节，firmware ID `a7976e910cea318f6083d29e528898ea2c7980b189ddfce3a295fb0c5de8a51c`）；base merged SHA256：`d44b20887809cf7a2d105500a469076396bf95b0708465003aaf153955af5cb4`（525152 字节，firmware ID `e9e93c3951835d0a94e89cc8cb965d2c0d3985ab7f52224478c6e59c7183bf50`）。head/base 编译日志中 `Power_Class` 无警告。

文档核对：`Power_Class.hpp` 新增返回值 0–100、-1、-2、`M5UNIFIED_PC_BUILD` 返回 100、AXP2101/IP5306 专属路径、电压估算局限及部分路径读失败返回 0 的说明，与当前实现一致。

## 影响与边界

- 新曲线降低中段读数（如 3700 mV 由 50 降至 36），固定低电量阈值会更早触发；PR 正文已说明。
- `M5UNIFIED_PC_BUILD`、IP5306、AXP2101 分支未改动。此表为固定策略曲线，不是按电芯实测拟合。

## 未覆盖项

- 实机硬件验证 NOT RUN：无真实电池、ADC 或充电/负载条件测量。
- 仅运行 StopWatch（ESP32-S3、M5PM1）公共换算路径；AXP192、ADC、INA226 和 2S 路径（Tab5/Tab5X/Roller72/PowerHub）未在虚拟设备上执行。
- 本地只构建 ESP-IDF 6.1 RISC-V/xtensa 中的 esp32s3 目标；Arduino 与其他 IDF 版本依赖 PR CI，评审时 CI 尚未全部结束。
