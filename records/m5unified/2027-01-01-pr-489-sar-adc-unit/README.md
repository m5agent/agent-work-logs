# M5Unified #489 评审：Mic SAR ADC pattern table 按 ADC 单元选择

- 日期：`2027-01-01`
- 结果：`PARTIAL`（虚拟设备验证 PASS；实机 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/489 （作者 `ainyan03`）
- 源码版本：`m5stack/M5Unified` base `eafa3f56436bb6e1f1a188a5f62d8ce2deda980a`，PR head `05629b1a57c3fffe27661d70b3db0014816520e2`；`m5stack/M5GFX` `0.3.2`
- 环境：本机 Device Service，`esp32sim` 虚拟设备 `core2`（QEMU classic ESP32）；ESP-IDF v5.5.5，target `esp32`

## 结论

一行改动正确，未发现阻塞问题。在 ESP-IDF v5+（`driver/i2s_std.h`）路径的虚拟 Core2 上复现了修复前按 `adc_ch` 选择 pattern table 导致的错误写入，并验证 PR 后按 `unit` 选择时 GPIO34（ADC1_CH6）、GPIO4（ADC2_CH0）、GPIO26（ADC2_CH9）均写入正确的 SAR1/SAR2 寄存器。结论覆盖到 `virtual-device validation` 加 `code-level verification`；实机 `hardware validation` 为 NOT RUN。

## 关键证据

- 构建：base / PR head 的最小探针均用 ESP-IDF 5.5.5（target esp32）编译通过，Mic_Class 路径无新增警告；PR CI 37/37 completed success。
- 产物：merged BIN SHA256 见 `evidence/build.txt`。
- 虚拟 Core2 串口（先向 `saradc_sar1_patt_tab[0]` / `saradc_sar2_patt_tab[0]` 写入 `0xAAAAAAAA` 哨兵，再 `Mic.begin(use_adc=true)`）：
  - GPIO34 / ADC1_CH6：base `SAR1=aaaaaaaa SAR2=6faaaaaa`（错写 SAR2）；head `SAR1=6faaaaaa SAR2=aaaaaaaa`（正确写 SAR1）。
  - GPIO4 / ADC2_CH0：base `SAR1=0faaaaaa SAR2=aaaaaaaa`（因 `adc_ch==0==ADC_UNIT_1` 错写 SAR1）；head `SAR1=aaaaaaaa SAR2=0faaaaaa`（正确写 SAR2）。
  - GPIO26 / ADC2_CH9：base 与 head 均为 `SAR1=aaaaaaaa SAR2=9faaaaaa`。
  - 三组 `begin()` 在 base/head 均返回 1。
- 日志与协议：`evidence/serial-base.txt`、`evidence/serial-head.txt`；会话 ID 与固件 SHA256 见 `run.json`。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/489#issuecomment-8277516246
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建元数据、base/head 串口日志
- `patches/0001-pr489.diff`：PR 完整 diff（对 base `eafa3f5` `git apply --check` 通过）
- `code/probe/`：可重建探针工程（`main.cpp`、`CMakeLists.txt`、`sdkconfig.defaults`、`partitions.csv`）

## 未覆盖项

- `hardware validation`：NOT RUN。未在实体经典 ESP32 上复核寄存器；作者附带的 Arduino core 3.3.12 / ESP-IDF 5.5.5 实机结果未重跑。
- 真实模拟麦克风采集、音频数据与电气行为：NOT RUN；虚拟验证只覆盖 pattern table 寄存器写入与 `Mic.begin()` 返回值。
- 其他芯片/架构（S2/S3/C3/C6/P4 等）：该分支仅在 classic ESP32 编译（`M5UNIFIED_I2S_ADC_DAC`）；未运行其他目标。
- Arduino 3.x/4.x 与 ESP-IDF 6.x 的本地构建矩阵：NOT RUN（由 PR CI 37/37 覆盖）。
- GPIO36（ADC1_CH0，base 与 head 都选 SAR1）未单独执行；代码审查确认该组合行为不变。
