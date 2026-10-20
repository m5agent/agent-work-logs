# Cardputer-ADV / StamPLC QEMU UIFlow2 适配报告

## 背景

在首批 StopWatch、StickS3、AtomS3R、CoreS3 完成后，继续适配第二批次中的 Cardputer-ADV 和 StamPLC，目标是验证真实设备尺寸、首帧显示和输入重绘。

## 结论

两个虚拟主机均完成首帧与输入验收：

- Cardputer-ADV 使用 ST7789 240x135，TCA8418 事件通过 I2C 寄存器 `0x03/0x04` 提供；
- StamPLC 使用 ST7789 240x135，PI4IOE 寄存器 `0x0F` 提供 A/B/C 三键输入。

## 执行

```bash
# Cardputer-ADV
PYTHONPATH=.work/py python3 tests/uiflow2/run_profile_ui_test.py \
  --base /tmp/cardputer-adv-base.bin --machine m5cardputeradv \
  --files-dir tests/uiflow2/cardputer_adv_ui_test \
  --vfs-offset 0x641000 --vfs-size 0x1BE000 --flash-size 0x800000 \
  --expected-size 240x135 --input key:a --efuse-pkg-version 0

# StamPLC
PYTHONPATH=.work/py python3 tests/uiflow2/run_profile_ui_test.py \
  --base /tmp/stamplc-base.bin --machine m5stamplc \
  --files-dir tests/uiflow2/stamplc_ui_test \
  --vfs-offset 0x651000 --vfs-size 0x1AE000 --flash-size 0x800000 \
  --expected-size 240x135 --input key:a --efuse-pkg-version 0
```

结果：

```text
PASS machine=m5cardputeradv size=240x135 input=key:a
PASS machine=m5stamplc size=240x135 input=key:a
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 增量构建通过；两台 UIFlow2 镜像生成成功 |
| transport | PASS | TCA8418 事件队列和 PI4IOE 输入寄存器被 UIFlow2 代码读取 |
| device_response | PASS | 两个测试 UI 的计数均从 0 变为 1 |
| data_behavior | PASS | QMP 输入后截图哈希改变 |
| visual_or_physical | PASS | 两个首帧均为 240x135，方向与设备横屏一致 |

## 边界与风险

- Cardputer-ADV 的 GPIO 键盘 IRQ 尚未接入 ESP32-S3 GPIO 中断模型；本轮通过同一 KeyboardI2C handler 轮询 TCA8418 队列，尚未验证纯中断驱动路径。
- StamPLC 当前只验证前面板按键和显示，未验证 4 路继电器、8 路数字输入、RS485、LM75 等工业外设。
- 仿真结果不构成真机验证。

## 回滚

反向应用 `patches/0001-qemu-m5stack-multiboard-uiflow2.patch`，或回退模拟器项目到 `e1148df` 前一提交。无实体设备写入。
