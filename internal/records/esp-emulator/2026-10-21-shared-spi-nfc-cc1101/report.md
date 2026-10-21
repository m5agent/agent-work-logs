# ESP-Emulator 共享 SPI NFC 与 CC1101 Cap 报告

## 背景

Cardputer-ADV 的 Cap 接口把 ST25R3916 NFC、CC1101 Sub-GHz、microSD 和
屏幕外设放在有限的 SPI/GPIO 资源上。此前 QEMU GP-SPI 模型只有单从设备
状态，无法让同一控制器在 CS12、CS6、CS5 之间切换。

## 实现

### 多从设备 GP-SPI

- GP-SPI 模型增加最多 4 个从设备槽位；
- GPIO 输出监听器从单回调扩展为每引脚 8 个回调；
- 每个 CS 独立触发对应从设备的 `set_cs`；
- MISO 结果缓冲在 CS 释放后仍可由 guest W0 寄存器读取；
- SD、ST25R3916 和 CC1101 可在同一 SPI2 控制器上交替访问。

### ST25R3916 SPI/NFCCap

实现 SPI 命令/寄存器、Space-B、FIFO load/read 和 ISO14443A 响应：

- REQA/WUPA；
- anticollision UID/BCC；
- SELECT SAK；
- Type 2 page read/write；
- 确定性 NTAG 数据：UID `DEADBEEF`，page4 `M5N1`。

### CC1101 Cap

实现 CC1101 配置/状态寄存器、命令 strobe、packet FIFO 和本地
TX-to-RX 回环：

- VERSION `0x14`；
- MARCSTATE 的 IDLE/FSTXON/TX/RX 状态；
- TX/RX FIFO 长度和 packet status；
- GDO0 完成脉冲；
- `M5CC1101` 发送后由官方 `cap.CC1101Cap` 回读。

## 验证

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --case cardputer-adv-sd --case cardputer-adv-imu \
  --case cardputer-adv-nfc --case cardputer-adv-cc1101 \
  --out-dir /tmp/m5-uiflow2-cardputer-shared-spi-regression-3

PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-final-59b

PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-final-59
```

结果：

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP32-S3 QEMU 重新构建 |
| transport | PASS | 多 CS GP-SPI、GPIO 监听、MISO/DMA 读回 |
| device_response | PASS | ST25R3916 UID/page、CC1101 状态和 packet FIFO |
| data_behavior | PASS | NFC 页写入回读、CC1101 `M5CC1101` 回环 |
| visual_or_physical | PASS（仿真） | 两个 UIFlow2 屏幕 PASS 标记 |
| real hardware | NOT RUN | 仅 QEMU 仿真 |

## 边界与风险

- 两个 Cap 使用确定性本地回环，不模拟无线传播或外部 NFC 标签；
- 真机验收仍为 NOT RUN；
- 当前完整快照补丁基于 `da100c9`，不代替上游最终合并策略；
- 未推送公开 GitHub。
