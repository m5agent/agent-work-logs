# ESP-Emulator AXP192 / Core2 legacy 兼容路径闭环报告

## 背景

核心模型需要支持不同硬件版本的同一产品，而不是只模拟当前 v1.1 主板。
Core2 早期版本使用 AXP192，Core2 v1.1 使用 AXP2101 + INA3221。

## 实现

- `m5core2` 板级初始化支持环境变量选择 legacy AXP192。
- AXP192 模型补齐：
  - chip ID 和状态寄存器；
  - 电池、VBUS、ACIN、APS、内部温度 ADC；
  - 充电/放电电流；
  - 电源功率寄存器；
  - GPIO/IRQ/PEK 寄存器文件；
  - 充电、电压、温度、电流 QOM 注入。
- AXP192 12/13 位 ADC 编码按 M5Unified 的读取公式校准。
- 回归确认默认 AXP2101 + INA3221 路径不变。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU ESP32 LX6 重新编译 |
| transport | PASS | SoftI2C GPIO 波形桥接到真实 QEMU I2C 总线 |
| device_response | PASS | chip ID `3`、状态 `0x24`、电压 `3899 mV`、电流 `300 mA` |
| data_behavior | PASS | QOM 注入改变 AXP192 ADC/状态寄存器 |
| visual_or_physical | PASS（仿真） | Core2 屏幕显示 `PASS` |
| real hardware | NOT RUN | 仅仿真 |

## 执行

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --case core2-audio \
  --case core2-power-monitor \
  --case core2-imu \
  --case core2-axp192
```

结果：`{"PASS": 4}`。

## 验证边界

- 仿真结果不能替代 Core2 真机验收。
- AXP192 的部分 board-specific power tree 仍由 M5Unified 初始化序列决定。
- ST25R3916 SPI/NFCCap 与 Tab5 高带宽外设仍未闭环。

## 风险与回滚

- 没有不可逆硬件操作。
- 回滚点为 `936f33e`。
