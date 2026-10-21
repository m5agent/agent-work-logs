# ESP-Emulator ESP32-C6 RMT 红外数据面闭环报告

## 背景

NanoC6 和 Nesso N1 使用 ESP32-C6 RMT 驱动红外发射，但此前 C6 机器没有
RMT 控制器模型。UIFlow2 `hardware.IR.tx()` 虽然返回，却没有真实符号数据面。

## 实现

- 新增 `esp32c6.rmt` SysBus 设备；
- 映射 `0x60006000` 控制寄存器和 `0x60006400` 符号 RAM；
- 支持 CH0/CH1 TX 和 CH2/CH3 RX；
- 支持 APB FIFO 写入与直接内存写入；
- TX_END/RX_END raw/status/enable/clear 和矩阵中断；
- `M5SW_RMT_TX_FILE` 捕获 32 位 RMT symbols；
- `M5SW_RMT_RX_FILE` 预留 RX 注入路径；
- 在 NanoC6/Nesso 的 UIFlow2 固件中执行官方 IR API。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU C6 RISC-V 目标重新构建 |
| transport | PASS | APB/FIFO/RAM/中断路径 |
| device_response | PASS | 34 个 NEC symbols |
| data_behavior | PASS | 解码为 address `0x56`, command `0xA3` |
| visual_or_physical | PASS（仿真） | Nesso IR 屏幕标记 |
| real hardware | NOT RUN | 仅仿真 |

## 验证命令

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --device nanoc6 --device nesso-n1

PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --case nesso-peripherals --case nesso-ir
```

## 验证边界

- C6 RMT RX 仅实现模型注入接口，尚无 C6 接收设备真实验收。
- C6 LEDC/GPIO 蜂鸣器仍为 planned。
- 仿真结果不能替代硬件验收。

## 风险与回滚

- 没有不可逆硬件操作。
- 回滚点为 `0128afd`。
