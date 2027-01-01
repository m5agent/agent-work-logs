# M5Unified #489 评审报告：Mic SAR ADC pattern table 按 ADC 单元选择

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/489 ，作者 `ainyan03`，英文条目。
- 基线 `eafa3f56436bb6e1f1a188a5f62d8ce2deda980a`；PR head `05629b1a57c3fffe27661d70b3db0014816520e2`（1 个 commit）。
- 改动文件：`src/utility/Mic_Class.inl`，1 行替换：
  `auto saradc_tab = (adc_ch == ADC_UNIT_1)` -> `auto saradc_tab = (unit == ADC_UNIT_1)`。
- 条目当时状态：OPEN，0 评论 / 0 review；mergeable；PR CI 37/37 completed success。
- 影响路径：仅 classic ESP32 上 `M5UNIFIED_I2S_ADC_DAC` 且使用 ESP-IDF v5+ `driver/i2s_std.h` 的 `Mic_Class::_mic_i2s_set_adc()`。

## 根因与代码审查

- 同函数中 `unit` 由 `pin_data_in >= 32 ? ADC_UNIT_1 : ADC_UNIT_2` 得到，并在前一行用于 `adc_ll_digi_set_convert_mode()`；`adc_ch` 是通道号（0..9）。
- `ADC_UNIT_1 == 0`，因此旧代码只在通道号为 0 时选择 `saradc_sar1_patt_tab`：ADC2 通道 0（如 GPIO4）会错误写入 SAR1，而所有非零通道号的 ADC1 引脚（如 GPIO34 = ADC1_CHANNEL_6）会错误写入 SAR2。
- 修复后用 `unit == ADC_UNIT_1` 选择表，与 ESP-IDF `adc_ll_digi_set_pattern_table()` 的 `table.unit == ADC_UNIT_1` 逻辑一致。作用域、寄存器读写掩码与 sentinel 行为不变，无 API/状态变化。
- 仓库内其余 `ADC_UNIT_1` 比较（`Mic_Class.inl:202`、`Mic_Class.inl:293`、`Power_Class.inl`）均已是按 unit 判断，无同类残留。

## 构建

- 工具链：ESP-IDF v5.5.5，目标 `esp32`（Xtensa LX6，classic ESP32）。
- 组件：M5Unified base `eafa3f5` / head `05629b1`；M5GFX `0.3.2`。
- 命令：`idf.py set-target esp32 && idf.py build`（16 MB flash，自定义分区表）。
- base/head 均 0 错误通过；仅有相同的 2 条既有 ESP-IDF `touch_sensor` 弃用警告，`Mic_Class.inl` 无警告。
- merged BIN（16 MB）：

  | 版本 | merged BIN SHA256 | 大小 |
  | --- | --- | --- |
  | base | `8c57cfd5b3968bb7536804e74b9d65b80c5dc3df81d2dcae646df4dd5ee972b1` | 431056 |
  | head | `d33e159ff0bb8afa124b34be392041b6e6f45f3414618a3d72abb01656c9cea9` | 431056 |

## 虚拟设备执行

本机 Device Service，`esp32sim` 虚拟设备 `core2`（QEMU classic ESP32）。探针创建 `m5::Mic_Class`，对每个引脚设置 `use_adc=true`、`i2s_port=I2S_NUM_0`，先将 `SYSCON.saradc_sar1_patt_tab[0]` 与 `SYSCON.saradc_sar2_patt_tab[0]` 写为 `0xAAAAAAAA`，再调用 `begin()` 并打印 `begin` 结果与两个寄存器，最后 `end()`。

| 角色 | 固件 | 会话 |
| --- | --- | --- |
| base | base merged BIN | `f2ccb1dbf96840729c73ca76f0246ab3` |
| head | PR head merged BIN | `1db0d542a32a47d18de7291e20464168` |

串口标记均在 `PR489_PROBE_DONE` 收尾；`begin()` 三组均返回 1。

| 引脚 / ADC 通道 | 期望（unit） | base（修复前） | head（修复后） |
| --- | --- | --- | --- |
| GPIO34 / ADC1_CH6 | SAR1=6f，SAR2=aa | `SAR1=aaaaaaaa SAR2=6faaaaaa`（错写 SAR2） | `SAR1=6faaaaaa SAR2=aaaaaaaa` |
| GPIO4 / ADC2_CH0 | SAR1=aa，SAR2=0f | `SAR1=0faaaaaa SAR2=aaaaaaaa`（错写 SAR1） | `SAR1=aaaaaaaa SAR2=0faaaaaa` |
| GPIO26 / ADC2_CH9 | SAR1=aa，SAR2=9f | `SAR1=aaaaaaaa SAR2=9faaaaaa` | `SAR1=aaaaaaaa SAR2=9faaaaaa` |

head 的寄存器结果与作者 PR 正文在 Arduino core 3.3.12 / ESP-IDF 5.5.5 实机上给出的 after 值逐字节一致（GPIO34 `SAR1=0x6F, SAR2=0xAA`；GPIO26 `SAR1=0xAA, SAR2=0x9F`；GPIO4 `SAR1=0xAA, SAR2=0x0F`）。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/489#issuecomment-8277516246
- PR 保持 `OPEN`。

## 结论

改动与描述一致，修复了 classic ESP32 ESP-IDF v5+ I2S ADC 路径按通道号误选 SAR ADC pattern table 的问题；虚拟 Core2 对照 base/head 验证了错误写入被纠正且正常通道行为未受影响，未发现阻塞问题。建议合并。

## 未覆盖

- `hardware validation`：NOT RUN；未在实体经典 ESP32 上复核，作者实机结果未重跑。
- 真实模拟麦克风采集/音频链路：NOT RUN；仅验证 pattern table 寄存器写入与 `Mic.begin()` 成功。
- 其他 target 与其他构建组合：未在本地逐一构建（PR CI 37/37 覆盖 Arduino 2.x/3.x/4.x、ESP-IDF、SDL native 等矩阵）。
- GPIO36（ADC1_CH0）组合未单独执行；代码审查确认 base/head 行为一致。

## 风险与回滚

- 影响面为 classic ESP32 ESP-IDF v5+ ADC 模式的 pattern table 选择；无 API 或持久化状态变化。
- 回滚：撤销该 commit 即可。
