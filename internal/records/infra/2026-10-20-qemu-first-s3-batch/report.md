# M5Stack QEMU 首批 ESP32-S3 多机型 UIFlow2 适配报告

## 背景

- 来源：用户要求把 StopWatch 之外的 ESP32 设备也做成虚拟主机，能够加载 UIFlow2 固件、看到与物理屏幕匹配的显示，并完成输入测试。
- 目标：先落地共享 ESP32-S3 后端的第一批 StickS3、AtomS3R、CoreS3，同时保持 StopWatch 回归。
- 约束：不修改 UIFlow2 应用代码；板级修复全部在 QEMU 模型和测试镜像构建侧完成；不以串口日志代替首帧和输入证据。

## 结论

首批三台 S3 设备已经完成首帧与输入验收，加上既有 StopWatch，当前共有四台 `ready` 虚拟主机。

根因分为三层：

1. M5GFX 在 ESP32-S3 上按 `PKG_VERSION` 选择 QFN56/LGA56 探测路径。该字段实际位于 BLOCK1 bit 117，而不是最初使用的 BLOCK0 字段；写错会让 StickS3 一直走 StopWatch/PaperMono 探测分支。
2. 通用 SPI 面板模型最初无法区分 M5GFX 的 DC 命令/数据相位，导致 ST7789 参数被当成命令。修正后 ST7789、ST7735、ILI9342 的初始化序列和像素写入均能解析。
3. CoreS3 使用 AXP2101、AW9523、FT5x06 和四线 PSRAM；软件 I2C 探测引脚也必须从 StopWatch 的 47/48 切换为 12/11。修正后板型探测、显示初始化和触摸读取全部走通。

## 改动范围

- 新增 `m5sticks3`、`m5atoms3r`、`m5cores3` machine；
- 新增通用 SPI panel、M5PM1/M5IOE1/AXP2101/AW9523/FT5x06/BMI270 设备组合；
- 加入 GPIO 开漏/输入语义和 I2C NACK 完成语义；
- 加入可变软件 I2C 引脚；
- 按板卡选择 PSRAM 模式；
- 新增 LittleFS 测试应用和生产镜像测试 runner。

## 执行

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_profile_ui_test.py \
  --base /tmp/sticks3-base.bin --machine m5sticks3 \
  --files-dir tests/uiflow2/sticks3_ui_test \
  --vfs-offset 0x651000 --vfs-size 0x1AE000 --flash-size 0x800000 \
  --expected-size 135x240 --input key:a --efuse-pkg-version 1

PYTHONPATH=.work/py python3 tests/uiflow2/run_profile_ui_test.py \
  --base /tmp/atoms3r-base.bin --machine m5atoms3r \
  --files-dir tests/uiflow2/atoms3r_ui_test \
  --vfs-offset 0x641000 --vfs-size 0x1BE000 --flash-size 0x800000 \
  --expected-size 128x128 --input key:a --efuse-pkg-version 1

PYTHONPATH=.work/py python3 tests/uiflow2/run_profile_ui_test.py \
  --base /tmp/cores3-base.bin --machine m5cores3 \
  --files-dir tests/uiflow2/cores3_ui_test \
  --vfs-offset 0xAA0000 --vfs-size 0x4C0000 --flash-size 0x1000000 \
  --expected-size 320x240 --input touch:160,183 --efuse-pkg-version 0
```

结果：

```text
PASS machine=m5sticks3 size=135x240 input=key:a
PASS machine=m5atoms3r size=128x128 input=key:a
PASS machine=m5cores3 size=320x240 input=touch:160,183
```

StopWatch 回归：

```text
PASS before=.../before.ppm after=.../after.ppm serial=.../serial.log
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 增量构建成功；三台官方 UIFlow2 镜像均可生成 |
| transport | PASS | QMP 输入事件到达设备模型；SPI 初始化序列与 I2C 触摸读取可见 |
| device_response | PASS | StickS3/AtomS3R 计数值、CoreS3 触摸计数均从 0 变为 1 |
| data_behavior | PASS | 输入前后 PPM 哈希不同，且视觉截图计数递增 |
| visual_or_physical | PASS | 135x240、128x128、320x240 三张首帧与目标显示尺寸匹配 |

## 未覆盖与风险

- 仅验证仿真链路，真实硬件仍需回归；仿真 PASS 不能替代真机 PASS。
- 当前 CoreS3 的音频、摄像头、RTC、RGB LED 和传感器只完成基础探测/占位，未做完整功能断言。
- Cardputer-ADV 的键盘矩阵、StamPLC 的工业 IO、StackChan 的舵机/音频、电子纸刷新仍在后续批次。
- 固件二进制是公开 M5Stack UIFlow2 v2.5.3 产物，本记录只保留 SHA256，不提交大体积镜像。

## 回滚

回滚 QEMU 侧时反向应用：

```bash
git apply -R patches/qemu-multi-board-uiflow2/0001-qemu-m5stack-multiboard-uiflow2.patch
```

测试工程和 profile 可直接回退到模拟器项目前一提交；不涉及实体设备写入。
