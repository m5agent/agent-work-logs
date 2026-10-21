# ESP-Emulator StamPLC CAN/RS485/蜂鸣器与传感器闭环报告

## 背景

用户要求所有现有和后续 M5Stack 虚拟主机不仅模拟显示与触摸，还要覆盖
IMU、音频、摄像头、NFC、LoRa、红外、舵机、SD、CAN、RS485、USB 等外设。
测试必须经过真实控制器、总线和芯片模型，不能在 Python 层直接伪造 API
返回值。

## 实现

### CAN

官方 StamPLC 资料确认 `CAN_TX=G42`、`CAN_RX=G43`。QEMU 为 ESP32-S3
TWAI 创建 CAN-bus，并连接一个可复用的虚拟 CAN 节点。官方
`hardware.CAN` 使用 `NO_ACKNOWLEDGE` 模式发送标准帧 `0x123`，虚拟节点
回送后，guest 的 SJA1000-compatible RX FIFO 收到同一帧。

### RS485

官方 PWR485 使用 UART2：`TX/BOOT=G0`、`RX=G39`、`DIR=G46`。QEMU 在
UART2 TX 字节回调上连接虚拟 RS485 节点，将字节回注 RX FIFO。测试通过
官方 `hardware.PWR485` 半双工模式写入并读取 `M5RS485`。

IDF v5.5.4 的 UART2 enabled 检查错误地读取 `PERIP_RST/CLK_EN0`，而真实
门控在 EN1。QEMU 时钟模型对 UART2 位做兼容镜像，保证未修改的驱动可以
完成端口初始化。

### 蜂鸣器

StamPLC 的 G44 蜂鸣器由 M5Unified 以 I2S 1-bit ΔΣ 流驱动，不是普通
GPIO PWM。官方 `Speaker.tone(3500, 250)` 产生的数据由现有 I2S TX DMA
路径抓取。PCM 为 65536 bytes，非零样本 18432，峰峰值 60855。

### MPU6886 与 LM75

MPU6886 的 accel/temp/gyro burst 为大端 16 位样本。原模型把高低字节顺序
返回反了，导致注入后的 gyro 被解码为异常大值。修正后，QOM 注入
`accel=(0.25,-0.50,0.75) g / gyro=(10,-20,30) dps`，官方 `Imu` API
精确回读。

LM75BDP 在 StamPLC I2C0 `0x48` 上返回 11-bit 二进制补码温度。
QOM 注入 `37.5 °C` 后读取 raw `0x2580`，按 `1/8 °C` LSB 解码一致。

## 执行与证据

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-final-41b
```

结果：`{"PASS": 41}`。

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-final-stamplc
```

结果：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`。

补丁在记录声明的干净基线上通过 `git apply --check`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 与 UIFlow2 测试镜像构建成功 |
| flash | PASS | 全量设备矩阵 13 台虚拟主机写入并校验 |
| transport | PASS | TWAI、UART2、I2C0、I2S 均走真实控制器/总线 |
| device_response | PASS | CAN 虚拟节点、RS485 对端、LM75、MPU6886 响应有效 |
| data_behavior | PASS | CAN/RS485 回环、IMU/温度注入和蜂鸣器 PCM 均随输入变化 |
| visual_or_physical | PASS | 五项测试的屏幕成功标记已保存 |
| real hardware | NOT RUN | 本轮全部证据来自 QEMU 仿真 |

## 边界与风险

本轮不做真机声明。剩余 `planned` 外设为 ES8388、SC2356 和 USB Host；
另有 8 个 `partial` 模型需要继续补寄存器或替代数据面。

## 回滚

源码回滚到 `2de6999`；QEMU checkout 可反向应用
`patches/0002-m5stack-peripheral-data-paths.patch`。
