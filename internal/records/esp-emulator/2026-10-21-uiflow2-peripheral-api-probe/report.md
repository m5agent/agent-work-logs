# StickS3/CoreS3 UIFlow2 外设 API 探测报告

## 背景与目标

统一矩阵此前主要验证固件启动、屏幕首帧和输入后重绘。用户进一步要求检查
UIFlow2 的 IMU、按键、摄像头及其他内置外设 API，以判断这些能力能否用于
UI 自动测试和设备中心。

本轮以 StickS3 和 CoreS3 为样本，要求每个 API 单独给出 PASS、PARTIAL 或
FAIL，不能把“页面发生变化”当作所有外设都通过。

## 实现

### 测试运行器

`run_profile_ui_test.py` 增加：

- 重复 `--input`，支持同一场景注入多个按键/触摸；
- `--qom-set`，在固件运行时注入 BMI270 accel/gyro 等 QOM 状态；
- `--serial-expect` 和 `--serial1-expect`；
- `--allow-static-frame`，用于摄像头这类只执行一次探测的场景。

新增 `run_peripheral_matrix.py`，统一运行：

- StickS3 peripheral probe；
- CoreS3 peripheral probe；
- CoreS3 camera probe。

### QEMU 外设修复

增量补丁 `qemu-m5stack-peripherals.patch` 修复/增加：

- StickS3 PWR：M5PM1 `BTN_STATUS` 之外，同时产生 M5Unified 实际轮询的
  `IRQ_STATUS3(0x42)` 事件；
- CoreS3 PWR：AXP2101 `0x49` short-press IRQ 注入和 write-one-to-clear；
- AXP2101 电源：电池百分比、电压、VBUS 电压和充电状态 QOM 可调；
- CoreS3 RTC：增加 PCF8563 `0x51` 时间寄存器模型；
- CoreS3 摄像头：增加 GC0308 `0x21` SCCB identity，使官方 camera
  初始化路径能够识别传感器。

## API 结果矩阵

| 设备 | API | 状态 | 观察 |
| --- | --- | --- | --- |
| StickS3 | `Imu.getType/isEnabled` | PASS | BMI270 type `6`，enabled `1` |
| StickS3 | `Imu.getAccel/getGyro` | PARTIAL | QOM 注入 `0.25,-0.5,0.75 / 10,-20,30` 后仍返回全零 |
| StickS3 | `BtnA/BtnB/BtnPWR` | PASS | 三个计数均从 0 到 1 |
| StickS3 | `Power.getBattery...` | PASS | 87%、4000mV、charging 1 |
| CoreS3 | `Imu.getType` | PASS | BMI270 type `6` |
| CoreS3 | `Imu.getAccel/getGyro` | PARTIAL | QOM 注入后仍为全零 |
| CoreS3 | `Imu.getMag` | FAIL | BMM150 未建模，返回不可信全零 |
| CoreS3 | `M5.Touch` | PASS | 触摸计数 0 到 1 |
| CoreS3 | `BtnPWR` | PASS | PWR 计数 0 到 1 |
| CoreS3 | `Power.getBattery...` | PASS | 87%、4000mV、charging 1 |
| CoreS3 | RTC | PASS | 输出有效日期时间 |
| CoreS3 | `camera.init(RGB565,QVGA)` | PASS | GC0308 识别及初始化成功 |
| CoreS3 | `camera.snapshot()` | PARTIAL | 返回 `None` |

## 执行

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix
```

本次结果：

```text
{"PARTIAL": 3}
```

StickS3/CoreS3 原 UI 回归：

```text
{"BLOCKED": 0, "EXCLUDED": 0, "FAIL": 0, "PASS": 2}
```

## 验证层级

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 两设备 UIFlow2 测试 VFS 镜像生成并启动 |
| flash | NOT RUN | 本外设探测使用已生成的 QEMU 镜像；烧录链路由既有矩阵覆盖 |
| transport | PARTIAL | GPIO 按键、FT5x06、M5PM1、AXP2101、PCF8563 有协议行为；LCD_CAM 缺失 |
| device_response | PARTIAL | 按键/触摸/电源/RTC 响应；BMI/BMM150/相机帧不完整 |
| data_behavior | PARTIAL | 输入计数变化；IMU 数据不随 QOM 变化 |
| visual_or_physical | PASS | 设备分辨率截图和三组探测状态图已保存 |
| real hardware | NOT RUN | 本轮仅为 QEMU 仿真 |
| delivery | PASS | 公共仓库提交与 CI |

## 后续工作

1. 修正 BMI270 初始化后的数据读取和 aux/BMM150 寄存器路径。
2. 为 CoreS3 增加 LCD_CAM DVP 采集、DMA 和可控测试图样。
3. 增加音频/麦克风/IR 的协议级验证，而不是只调用 API。
4. 在真实 StickS3/CoreS3 上复测同一脚本。
