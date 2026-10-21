# ESP-Emulator PMIC 最终回归与目录拆分报告

## 背景

M5PM1 和 AXP192 完成后，需要确认默认 AXP2101/INA3221 Core2 路径、
StopWatch/StickS3/PaperMono/PaperColor 电源路径及所有设备的显示/触摸没有
回归。同时需要明确 ST25R3916 I2C 与 SPI 两种传输的完成状态。

## 结论

- 外设矩阵：`48 PASS`，0 FAIL。
- 设备矩阵：13 PASS，1 EXCLUDED（CardputerZero），0 FAIL。
- 外设目录：51 models，47 simulated，0 partial，4 planned。
- 当前设备使用的 ST25R3916 I2C 路径已有 PaperMono/StackChan 双向证据。
- ST25R3916 SPI/NFCCap 被拆成独立 planned 模型。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU S3/C6/LX6 目标可构建 |
| transport | PASS | 48 个外设用例覆盖 I2C/SPI/UART/I2S/RMT/SDIO/CAN 等路径 |
| data_behavior | PASS | QOM/GDB/文件注入改变 UIFlow2 API 或屏幕结果 |
| visual_or_physical | PASS（仿真） | 完整设备矩阵首帧、输入重绘和截图校验 |
| real hardware | NOT RUN | 本轮仅仿真 |

## 验证命令

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-final-48

PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-final-48
```

## 验证边界

- 仿真 PASS 不是实机 PASS。
- Tab5 仍使用 esp-emu 的 P4 framebuffer/touch 邮箱；ES8388、
  SC2356/MIPI-CSI、USB Host 等数据面尚未闭环。

## 风险与回滚

- 没有不可逆硬件操作。
- 代码回滚点见 `run.json`。
