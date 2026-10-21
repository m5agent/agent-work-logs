# ESP-Emulator Core2 v1.1 音频与电源监控闭环报告

## 背景

用户要求所有现有和后续 M5Stack 虚拟主机不仅模拟显示与触摸，还要把 IMU、
音频、PDM、摄像头、NFC、LoRa、红外、舵机、SD、CAN、RS485、USB 等外设
接入真实控制器、总线和芯片模型。测试不得在 Python 层直接伪造 API 返回值。

## 现象与根因

### Core2 被错误识别为旧版硬件

固件 SKU 为 `K010-V11`，官方 Core2 v1.1 原理图使用 AXP2101 + INA3221。
原板级模型把 AXP192 挂在 `0x34`，导致 M5Unified 检测为旧版 Core2，
NS4168 的 ALDO3 使能路径没有执行。

修正为 AXP2101 后，UIFlow2 正确识别 v1.1 电源芯片并写 ALDO3；QOM
`speaker-enabled` 可从 false 变为 true。

### Classic ESP32 I2S 未实现

QEMU 的 Core2 I2S0/I2S1 地址原先都是 unimplemented。UIFlow2
`Speaker.begin()` 会返回成功，但 I2S 没有 DMA 描述符消费和 EOF 中断，
麦克风缓冲区始终为静音。

新增 ESP32 classic I2S 模型，直接读取 IDF 生成的 `lldesc_t`：

- TX 逐描述符读取 guest 内存，产生 `OUT_EOF`，保存实际 PCM；
- RX 向 guest 描述符写入注入 PCM，更新 length，产生 `IN_SUC_EOF`；
- 支持 reset、link start/stop/restart、interrupt enable/clear 和错误状态。

### INA3221 未建模

新增三通道 INA3221 模型：

- manufacturer ID `0x5449`，die ID `0x3220`；
- bus voltage 使用 `8 mV/LSB`；
- shunt voltage 使用 `40 uV/LSB`；
- QOM 注入物理 voltage/current 和 shunt resistance；
- Core2 板级在 I2C0 `0x40/0x41` 挂接模型。

## 改动范围

- ESP32 classic I2S0/I2S1 控制器和 linked-list DMA 数据面；
- Core2 v1.1 AXP2101 板级挂接和 ALDO3 功放状态；
- INA3221 寄存器模型和 QOM 注入；
- Core2 扬声器、麦克风和 INA3221 三项 UIFlow2 测试；
- Core2 设备档案、外设目录、测试矩阵和 QEMU 增量补丁；
- 外设矩阵对 Core2 `-m 0`、无 eFuse driver 和重试策略的通用支持。

## 执行与证据

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir /tmp/m5-uiflow2-peripheral-matrix-ina-final
```

结果：`{"PASS": 36}`。

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_device_matrix.py \
  --out-dir /tmp/m5-uiflow2-device-matrix-core2-ina-final
```

结果：`{"BLOCKED": 0, "EXCLUDED": 1, "FAIL": 0, "PASS": 13}`。

PCM 校验：

```text
PCM bytes=32768 samples=16384 nonzero=16356 peak_to_peak=46091
```

INA3221 注入 `4800 mV / 240 mA` 后：

```text
id=0x3220
bus raw=600
shunt raw=60
```

补丁在记录声明的干净基线上通过 `git apply --check`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 与 UIFlow2 测试镜像构建成功 |
| flash | PASS | 全量设备矩阵 13 个 ESP32 虚拟主机写入并校验 |
| transport | PASS | ESP32 I2S0/I2S1、I2C0 和 DMA 描述符均产生真实行为 |
| device_response | PASS | AXP2101、NS4168 使能、SPM1423 RX、INA3221 响应有效 |
| data_behavior | PASS | PCM 非静音、麦克风注入值和 INA3221 寄存器随 QOM 注入变化 |
| visual_or_physical | PASS | Core2 三项测试成功标记和 320x240 画面已保存 |
| real hardware | NOT RUN | 本轮全部证据来自 QEMU 仿真 |

## 边界与风险

Core2 仍存在偶发 PSRAM/cache 崩溃，测试通过 `-m 0` 和最多两次重试验收；
这不是根因修复。所有结果均为仿真 PASS，不得对外宣称真机 PASS。

剩余外设包括 CAN/RS485、蜂鸣器、USB Host、Tab5 MIPI-CSI/ES8388/
ST7123、ESP32-C6 RMT/IR 和 ST25R3916 SPI/NFCCap。

## 回滚

源码回滚到 `e9f8fc1`；QEMU checkout 可反向应用
`patches/0002-m5stack-peripheral-data-paths.patch`。
