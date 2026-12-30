# M5Unified getBatteryLevel 分段线性曲线评审

- 日期：`2026-12-30`
- 结果：`PARTIAL`（virtual-device validation + host-level test + build）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/483 （Fixes #482）
- 源码版本：`m5stack/M5Unified` base `1ec39168364350a1dd2b16e3773e323c6df7e30c`，PR head `8d8c83d3c3a3c9a51cea6dd6263aaace3471484f`
- 环境：macOS arm64、ESP-IDF 6.1（esp32s3）、clang++ C++11；虚拟设备 StopWatch（esp32sim，M5PM1）

## 结论

未发现阻塞问题。PR 将公共电压换算从 `(mv-3300)*100/800` 改为 3300/3500/3600/4100 mV 的四点整数分段线性表，并补充返回值和 PMIC 差异文档。虚拟 StopWatch 上通过 M5PM1 注入电压逐一比对，head 输出与 PR 表格及 host 单测一致；base 与 head 的差异也由同一虚拟设备复核。`NaN` 与 `-Inf` 在 head 返回 0，`+Inf` 返回 100。

## 关键证据

- 构建：ESP-IDF 6.1 esp32s3 编译 head/base 探针固件成功，`Power_Class` 无警告；head merged SHA256 `b3873eba5504169e298e5efb3b1b7089e117ff3cad72cee826045b72fe606648`（525168 字节），base `d44b20887809cf7a2d105500a469076396bf95b0708465003aaf153955af5cb4`。
- 虚拟设备：StopWatch 运行 head 探针，QOM `/machine/m5pm1` `vbat-mv` 依次设为 3200…4200，返回 0、0、5、7、9、10、15、18、20、28、36、52、68、84、99、100、100、100；base 同输入为 0、0、12、18、24、25、31、36、37、43、50、62、75、87、99、100、100、100。
- Host：提取 head/base 原样换算块，C++11 `-Wall -Wextra -Werror` 编译；-1000..5000 mV 每 0.5 mV 扫描单调性与范围均无失败。
- 原始数据见 `evidence/head-summary.json`、`evidence/base-summary.json`、串口与 host 输出。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：虚拟设备串口、注入记录与 host 输出
- `code/`：host 测试源码与探针源码/分区配置

## 未覆盖项

- 实机硬件验证 NOT RUN：未测量真实电池的充放电曲线、ADC 校准或充电/负载偏差。
- 仅执行 StopWatch（ESP32-S3、M5PM1）公共换算路径；AXP192、ADC、INA226 与 2S（Tab5/Tab5X/Roller72/PowerHub）路径未在虚拟设备上运行。
- 评审时 PR CI 仍在运行（部分 job 通过），未等待完整矩阵结束。
