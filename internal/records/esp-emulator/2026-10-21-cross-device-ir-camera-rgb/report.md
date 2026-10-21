# ESP-Emulator 跨设备 IR / 摄像头 / RGB 补测报告

## 背景

设备目录中存在已登记但未逐设备验收的外设。为了满足“不只显示和触摸”的
目标，需要把共享控制器/总线模型在每台实际设备上跑通官方 UIFlow2 API。

## 新增验证

### 红外发送

AtomS3R、Cardputer-ADV 和 PaperColor 均调用官方 `hardware.IR.tx()`：

- ESP32-S3 RMT0 真实符号内存；
- QEMU 抓取 RMT symbols；
- 宿主按 NEC T0H/T1H 时长解码；
- 地址 `0x56`、命令 `0xA3` 全部一致。

### StackChan 摄像头

- GC0308 SCCB 身份；
- ESP32-S3 LCD_CAM；
- GDMA RX 描述符和半缓冲完成事件；
- `camera.snapshot()` 返回 320×240 RGB565；
- 图像写回 StackChan 屏幕。

### PaperMono RGB

PaperMono 不是 NeoPixel RAM，而是：

- 红色：M5PM1 `PWR_CFG` PWR LED 位；
- 绿色：M5IOE1 G8 + PWM；
- 蓝色：M5IOE1 G9；

`M5.Led.setAllColor(0x00FF00)` 后回读得到 `r=0 g=1 b=0 pwm=4080`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 既有 QEMU S3 构建可直接执行新增用例 |
| transport | PASS | RMT、I2C、LCD_CAM、GDMA 路径 |
| device_response | PASS | NEC symbols、RGB register/PWM、RGB565 frame |
| data_behavior | PASS | 输入颜色/相机帧改变设备寄存器或屏幕内容 |
| visual_or_physical | PASS（仿真） | StackChan/PaperMono 截图 |
| real hardware | NOT RUN | 仅仿真 |

## 执行

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --case atoms3r-ir \
  --case cardputer-adv-ir \
  --case papercolor-ir \
  --case stackchan-camera \
  --case papermono-rgb
```

结果：`{"PASS": 5}`。

## 验证边界

- 仿真结果不能替代真机。
- NanoC6 使用 ESP32-C6 RMT，目前仍未实现。
- Nesso N1 的蜂鸣器和 IR 仍需 C6 音频/RMT 数据面。

## 风险与回滚

- 没有不可逆硬件操作。
- 回滚点为 `8d757e1`。
