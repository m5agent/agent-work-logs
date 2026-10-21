# ESP-Emulator 外设控制器与数据面闭环报告

## 背景与目标

此前模拟平台已经完成 13 台 ESP32 主控的 UIFlow2 启动、屏幕首帧、触摸/按键重绘，
但非显示外设大多只做到芯片身份识别。用户要求：

- 不只模拟显示和触摸；
- IMU、电源、RTC、音频、摄像头、继电器、总线等都要打通；
- 未知芯片型号必须查官方文档或原理图；
- 后续新增设备也必须通过统一外设契约，不能只做外壳和屏幕；
- 高带宽外设不能通过 Python 层伪造 API 返回值。

本轮目标是建立可持续扩展的控制器/芯片/数据面分层，并把已有目标设备推进到
UIFlow2 API 可自动断言。

## 根因与实现

### ESP32-S3 I2C

ESP-IDF 以 32 位访问写入 FIFO 地址和数据。原模型每个 32 位访问只消费一个字节，
BMI270 软复位后的配置上传因此被截断。修复包括：

- FIFO RAM 按小端 4 字节读写；
- RESTART 前结束上一次 QEMU I2C 事务；
- 软件 I2C 探测切换到硬件控制器时清理残留总线所有权。

修复后 BMI270 在 StickS3、AtomS3R 和 CoreS3 上均完成完整 config blob 上传。

### I2C 器件模型

补齐或修正：

- BMI270 accel/gyro 与 BMM150 Sensor Hub AUX；
- INA226 校准、shunt/bus/power/current、manufacturer/die ID；
- AXP2101、M5PM1、AXP192；
- PCF8563/BM8563、RX8130CE；
- MPU6886、LM75、SHT40、LTR553；
- AW9523、M5IOE1、PI4IOE5V6408、TCA8418、FT5x06、CST820；
- ST25R3916、ES7210、ES8311、AW88298 基础端点。

所有动态状态优先使用 QOM 注入，不在 UIFlow2 测试脚本里伪造 API 返回值。

### 摄像头数据面

新增 `m5.lcd-cam` 模型：

- 实现 ESP32-S3 `CAM_CTRL/CAM_CTRL1`、VSYNC 中断和 INT RAW/ENA/CLR；
- 通过真实 GDMA RX 描述符链写入 RGB565 数据；
- 按 camera 驱动使用的半缓冲事件连续交付，最后触发 VSYNC；
- 支持 `M5SW_CAMERA_FRAME` 注入宿主原始 RGB565 帧；
- 验证 `camera.snapshot()` 返回 `320x240 / 153600 bytes` 并可由
  `M5.Display.show()` 显示。

### Follow-up：PaperMono SD 与 RMT/NEC 红外

后续把两个高价值外设从占位推进到数据面闭环：

- PaperMono 按键此前被 EPD 面板的 GPIO 输出锁存遮盖，现改为面板驱动的
  外部机械按键线；SD 通过 QEMU DWC SDMMC 控制器和 `-drive if=sd` 原始镜像，
  UIFlow2 `SDCard.writeblocks/readblocks` 完成同块回读；
- ESP32-S3 RMT 原本是 unimplemented。新增 APB 寄存器、`RMTMEM` 符号内存、
  通道状态与 `TX_END/RX_END` 中断。TX 从 RMT0 硬件内存抓取 34 个 NEC
  symbol；RX 向 RMT4 硬件内存注入 34 个 symbol，UIFlow2 `hardware.IR`
  回调返回地址 `0x56`、命令 `0xA3`。
- PaperMono/StackChan 的 ST25R3916 使用 I2C 模式。模型实现命令/寄存器/
  FIFO、REQA/WUPA、anticollision、SELECT 和 NTAG 页读写；两台设备均通过
  UIFlow2 `hardware.NFC` 检测 UID `DEADBEEF` 并完成写页回读。
- StackChan 的 Si12T 身体触摸补齐 OUTPUT1 三点解码；M5IOE1 的 12 路
  NeoPixel RGB RAM 通过 I2C 写入并从模型回读 RGB565。
- StopWatch 的 `Power.setVibration()` 写入 M5IOE1 PWM1 12 位 duty 和 enable，
  测试再通过同一 I2C 寄存器读回开启/关闭状态。

### 外设契约

新增 `platform/peripherals/catalog.json`、schema、模板和 CI 校验。当前登记
`48` 个模型、`14` 台设备。校验会检查：

- 设备与 profile 是否一致；
- 官方文档/原理图 evidence 是否存在；
- 每个 sensor/control capability 是否有模型覆盖；
- 高带宽模型标记 `simulated` 时是否声明 `data_plane`；
- 新设备是否漏登记 IMU、音频、继电器等能力。

## 执行

外设矩阵：

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-final
```

结果：

```text
{"PARTIAL": 1, "PASS": 13}
```

全量设备矩阵：

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-device-matrix-after-rmt \
  --flash-transport direct --allow-blocked
```

结果：

```text
{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}
```

构建与静态检查：

```bash
ninja -C .work/M5StopWatch-QEMU/build/qemu/build qemu-system-xtensa
python3 platform/tests/test_catalog.py
python3 platform/tests/test_qemu_profiles.py
python3 platform/tests/test_peripheral_catalog.py
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 -m compileall -q platform tests
git diff --check
```

QEMU 补丁在干净基线上应用 `qemu-multi-board-uiflow2` 和
`qemu-core2-qemu-esptool` 后通过 `git apply --check`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 编译；Python 入口编译 |
| flash | PASS | 全量设备矩阵使用 host image；既有 esptool 链路未回归 |
| transport | PASS | I2C、GPIO、LCD_CAM、GDMA、DWC SDMMC、RMT、SPI/面板路径有实际寄存器/数据行为 |
| device_response | PASS | BMI270/BMM150/INA226/RTC/Touch/Relay 返回协议级有效值 |
| data_behavior | PASS | QOM 注入值随 API 回读变化 |
| visual_or_physical | PASS | 六台设备最终屏幕截图，摄像头帧实际显示 |
| IR / SDMMC / NFC / body / actuator | PASS | IR、SD、NFC、Si12T、RGB PWM 和 StopWatch vibration 均完成数据面验证 |
| audio/USB/RF | NOT RUN | 分别仍为 partial/planned |
| real hardware | NOT RUN | 本轮没有实机验收 |
| delivery | PARTIAL | 源码已本地提交；按实机验证门禁未推送公开仓库 |

## 验证边界

- 所有 PASS 均为 QEMU 仿真，不等于实机 PASS。
- CoreS3 LTR553 `M5.Als` 仍返回 0。
- 音频/麦克风/扬声器尚无 PCM ring buffer。
- ESP32-C6 RMT/IR、Cardputer/PaperColor SPI SD、USB Host、SX1262、
  ST25R3916 SPI/NFCCap 路径未闭环。
- Tab5 P4 的摄像头/音频数据面不在本轮 QEMU S3 模型范围内。
- 由于没有实机复测，本轮不向公开 GitHub 发布新提交或公开工作记录。

## 风险与回滚

- 回滚源码：`git revert 07d2b62`（follow-up），必要时继续回退 `560d406`。
- 回滚 QEMU：先反向应用增量 patch，再回退到既有板级补丁基线。
- 摄像头测试图样为确定性仿真数据，不能用于图像质量、曝光、色彩或真实光学性能判断。
- 外设注入值不得作为电源、射频、音频或传感器实机性能证据。
