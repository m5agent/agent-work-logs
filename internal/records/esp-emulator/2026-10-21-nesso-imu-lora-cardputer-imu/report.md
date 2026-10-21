# ESP-Emulator Nesso IMU/LoRa 与 Cardputer IMU 数据面报告

## 背景

多设备 UIFlow2 虚拟主机已经完成显示、触摸、音频、SD、IR 等路径，但
Nesso N1 的 BMI270 只有最小芯片 ID 响应，Cardputer-ADV 的 BMI270 没有独立
闭环用例。Nesso 的 SX1262 虽然已登记为模拟，但没有经过该板共享 SPI2
引脚和 GPIO 片选验证。

目标是把这些路径推进到“控制器/总线 -> 芯片模型 -> UIFlow2 API -> 屏幕”
闭环，并保持所有现有设备矩阵不回归。

## 实现

### BMI270

- C6 板级 I2C 模型增加 `CHIP_ID`、软复位、`INIT_DATA` burst、
  `INIT_CTRL`、数据就绪和 LSB-first accel/gyro 采样寄存器；
- 增加 QOM `accel-x/y/z`、`gyro-x/y/z` 注入；
- Nesso 路径为 I2C `0x68`，Cardputer-ADV 路径为 I2C `0x69`；
- UIFlow2 测试使用官方 `Imu.getAccel()` / `Imu.getGyro()`，未替换 API。

### Nesso SX1262

- 在 ESP32-C6 SPI2 模型补齐 `SPI_DMA_INT_RAW.TRANS_DONE` 及清除/使能寄存器语义；
- SX1262 模型实现命令、参数、状态、寄存器、IRQ、TX/RX FIFO 和本地回环；
- Nesso 的 SCK/MOSI/MISO 为 `G20/G21/G22`，显示 CS 为 `G17`，LoRa CS 为
  `G23`，BUSY/IRQ 为 `G19/G15`；
- 测试使用官方 `lora.SX1262` 驱动。UIFlow2 `hardware.LoRa` 包装器会重新
  初始化 ST7789 已占用的硬件 SPI2，因此测试使用同一驱动的
  `machine.SoftSPI`，仍在同一组物理 GPIO 上完成位流、片选和芯片交互。

### C6 I2S 诊断

新增 C6 I2S TX/RX 寄存器前端和 GDMA 连接骨架，用于定位 GPIO11 蜂鸣器。
当前 `Speaker.begin()` 和 I2S/GDMA 启动可见，但 GDMA 缓冲仍全零，不能把
蜂鸣器从 `planned` 改成 `simulated`。

## 验证

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-final-57

PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-final-57
```

结果：

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU C6 RISC-V 目标重新构建 |
| transport | PASS | I2C BMI270、共享 SPI2/GPIO23 LoRa 数据面 |
| device_response | PASS | BMI270 采样值、SX1262 packet FIFO 回读 |
| data_behavior | PASS | QOM 物理量/`M5LORA` 输入与 UIFlow2 返回值一致 |
| visual_or_physical | PASS（仿真） | 三张 UIFlow2 屏幕标记截图 |
| real hardware | NOT RUN | 仅 QEMU 仿真 |

静态检查：`platform/tests` 16 项全部通过；JSON 可解析；`git diff --check` 通过；
C6 QEMU patch 对 `febae18` 的 `git apply --check` 通过。

## 边界与风险

- Nesso 的蜂鸣器仍为 planned，不能宣称全部外设已经闭环；
- 当前 LoRa 回环是单芯片本地回环，不模拟空口传播、信道冲突或第二台 LoRa 设备；
- 仿真 PASS 不代表真机 PASS，真机验收仍为 NOT RUN；
- 本轮未推送公开 GitHub，也未执行 `scripts/publish.sh`。
