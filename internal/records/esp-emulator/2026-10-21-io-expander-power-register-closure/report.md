# ESP-Emulator IO 扩展器与 Nesso 电源外设闭环报告

## 背景

- 来源：继续补齐所有 M5Stack 虚拟主机的非显示外设。
- 需求：显示和触摸之外，GPIO、ADC、PWM、中断、电源、电量计、充电器
  等外设也必须经过真实控制器、总线和芯片模型闭环。
- 目标：消除只返回固定值的测试替身，让 UIFlow2 驱动实际读写外设寄存器。

## 结论

- 状态：`PARTIAL`。仿真侧 46 项外设矩阵和 13 台 ESP32 设备矩阵通过；
  真机未执行。
- 关键判断：扩展 IO 和 Nesso 电源路径已具备可注入、可回读、可中断验证的
  数据面，不再是初始化占位模型。
- 改动范围：QEMU I2C 设备模型、ESP32-C6 Nesso 板级模型、UIFlow2 测试、
  设备/外设目录和文档。

## 实现

### AW9523B

- 实现输入/输出/方向、GPIO 模式、中断使能、芯片 ID 和软件复位。
- 输出引脚由输出锁存驱动，输入引脚读取 QOM 注入的 16 位外部电平。
- 读取输入寄存器会清除本 bank 的中断状态；CoreS3 的 AW9523 INTN 同步到
  GPIO21。

### PI4IOE5V6408

- 按数据手册实现 `0x01/03/05/07/09/0B/0D/0F/11/13` 寄存器。
- 覆盖软件复位、方向、输出、高阻、上下拉、输入默认值、输入状态和
  read-to-clear 中断状态。
- StamPLC 使用 `0x43` 的按键/RGB；Nesso N1 同时挂载 `0x43` 和 `0x44`。

### M5IOE1

- 覆盖 GPIO 方向、输出、输入、上下拉、推挽/开漏和输入注入。
- 加入 ADC 通道、内部温度、12 位 PWM、write-zero-to-clear IRQ 状态、
  reset key、NeoPixel RAM 和既有振动 PWM 路径。

### Nesso N1 电源

- BQ27220 `0x55`：标准命令、mux 读通道、电压/电流/电量注入。
- AW32001 `0x49`：芯片 ID、充电配置与充电状态。
- QMP 键盘 A/B 事件进入 E0 P0/P1，并锁存 PI4IOE 中断状态。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU S3/C6 目标重新编译；Python 测试脚本 `py_compile` 通过 |
| transport | PASS | AW9523/PI4IOE/M5IOE1/BQ27220/AW32001 均经 I2C 控制器和总线事务 |
| device_response | PASS | 芯片 ID、方向、输出、输入、ADC、PWM、中断状态和电源寄存器回读 |
| data_behavior | PASS | QOM 注入后 UIFlow2 API/屏幕结果随输入变化 |
| visual_or_physical | PASS（仿真） | 三张屏幕证据显示 PASS 标记和关键值 |
| real hardware | NOT RUN | 本轮仅执行 QEMU/esp-emu 仿真 |

### 执行

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-final-clean-46

PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-final-46
```

结果：

```text
peripheral matrix: PASS 46
device matrix: PASS 13 / EXCLUDED 1 / FAIL 0
```

## 验证边界

- QEMU PASS 不是真机 PASS，不能作为外部修复或发布声明。
- Tab5 当前仍依赖 esp-emu 的 P4 framebuffer/touch 邮箱；ES8388、
  SC2356/MIPI-CSI、ST7123 完整数据面和 USB Host 未闭环。
- M5PM1、AXP192、ST25R3916 仍有 partial 状态，不能宣称全部寄存器语义完成。
- CardputerZero 是 Linux ARM64 目标，继续排除在 ESP32 UIFlow2 仿真范围外。

## 风险与回滚

- 本轮没有不可逆硬件操作。
- 回滚点为 `aff5061`；QEMU 可按顺序撤销增量补丁恢复。
- 后续若新增设备，必须先登记芯片、总线、地址、注入接口和测试证据，禁止在
  Python 测试层伪造外设返回。
