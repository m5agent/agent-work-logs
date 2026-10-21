# ESP-Emulator M5PM1 完整寄存器模型闭环报告

## 背景

- 来源：外设目录中 `m5pm1` 仍是 partial。
- 需求：不仅读取电池电压，还要覆盖 GPIO、ADC、PWM、IRQ、唤醒和低功耗控制。
- 目标：官方 UIFlow2 驱动可以读写真实寄存器路径，测试结果随 QOM 注入变化。

## 实现

- 设备信息：4 字节信息块和 12 字节 UID。
- 电源：PWR_SRC、PWR_CFG、HOLD、电池 LVP、VREF/VBAT/VIN/5VINOUT。
- GPIO：方向、输出锁存、输入、上下拉、推挽/开漏、输入中断。
- ADC：通道 1/2/6，QOM 注入毫伏和温度。
- PWM：共享频率、两个 12 位占空比通道、极性和使能。
- NeoPixel：数量、RGB565 RAM、刷新位。
- 低功耗：wake source、看门狗、32 位定时器、RTC retention RAM。
- IRQ：GPIO/system/button status 与 mask，写 0 清除。
- Button：按键电平、粘滞事件位和 button IRQ。

测试运行器同时改为把测试目录内的所有 `.py` 文件写入 VFS，使未冻结在
固件中的官方驱动也能参与真实 I2C 测试。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU S3 重新编译；测试脚本和驱动 `py_compile` 通过 |
| transport | PASS | M5PM1 所有测试经 ESP32-S3 I2C 总线事务 |
| device_response | PASS | 设备 ID、UID、电源、GPIO、ADC、PWM、IRQ 和 RTC RAM 回读 |
| data_behavior | PASS | QOM 输入和模拟量改变后 UIFlow2 API 返回对应值 |
| visual_or_physical | PASS（仿真） | StopWatch 屏幕显示 `PASS` 和 `g=10 irq=02 adc=2048,1489` |
| real hardware | NOT RUN | 本轮仅 QEMU 仿真 |

## 验证命令

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --case stopwatch-m5pm1-full

PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --case sticks3-peripherals \
  --case stopwatch-peripherals \
  --case papermono-peripherals \
  --case stopwatch-m5pm1-full
```

## 验证边界

- 仿真 PASS 不等于真机 PASS。
- `axp192` 与 `nfc-st25r3916` 仍为 partial。
- `es8388`、`sc2356`、`usb-host` 仍为 planned。
- Tab5 P4 的高带宽外设仍受当前 esp-emu 数据面限制。

## 风险与回滚

- 没有不可逆硬件操作。
- 回滚点为 `62701d8`。
