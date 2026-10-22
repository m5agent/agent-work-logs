# UIFlow2 StickS3 网络探针报告

## 背景

上一里程碑已证明 ESP32-C6 的 WiFi+BLE 数据面。本轮要回答两个问题：

1. 同一套设备级 probe 是否能直接覆盖 ESP32-S3 StickS3；
2. 热门公开固件在板级初始化、网络和 radio 三层之间应如何归因。

## 实现与运行

### StickS3

从 UIFlow2 `v2.5.3` 源码构建 StickS3。原厂配置使用 native USB CDC，且
`MICROPY_HW_ENABLE_UART_REPL=0`，因此 `esp-emu` 的 UART0 marker 不可见。
测试仅在本地 `.work` checkout 临时改为 UART REPL 构建，构建完成后恢复源文件。

运行时使用：

```text
esp-emu 0.50.0
chip=esp32s3
psram=8M
console=uart0
net=user
ble=external Bumble HCI
```

结果：

```text
marker:1 = true  (WiFi connected)
marker:2 = true  (UIFLOW_WIFI_RESULT: PASSED)
marker:3 = true  (UIFLOW_BLE_READY)
ble_probe = true
ble_device_to_host = true
```

组合镜像：

```text
sha256=f735e3b256f22e3071787351595415e8296071c5fea2a52c8bb3f72b9db483e8
elf_sha256=d66370b962d337bc880df44bec2833f2a6477dba4e665261b01aff1150a89d01
```

### 公开固件候选

通过 M5Burner 公共查询取得候选，再用项目下载解析器实际请求 BIN：

- `Bruce 1.15-m5stack-sticks3`：当前 CDN URL HTTP 404；
- `WiFi & BLE Radar ADV + channel scanner 3.1`：当前 CDN URL HTTP 404；
- `WiFi CSI Radar ADV + m5 launcher 2.0`：HTTP 200，4 MiB，
  SHA256 `86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431`。

CSI Radar BIN 的静态镜像：

- ESP32-S3 bootloader、分区表和应用镜像均有效；
- app0 大小 3 MiB，资源/日志可读；
- 这是公开 BIN，不是 UIFlow2 原厂应用。

## 归因

CSI Radar 在 `esp-emu` 的启动尾部为：

```text
auto detect board:146
[error] Keyboard: Unsupported board type: 146
```

当前 `boards.hpp` 中 146 是 `board_M5PowerHub`，因此错误发生在 M5GFX/键盘
板级识别，不是 WiFi association。QEMU `m5cardputeradv` 对同一镜像则打印
`auto detect board:14`，即旧 Cardputer，随后重启；同样没有进入可断言的
网络阶段。

这说明当前两个后端都缺少该公开固件所需的完整板级自检语义：

- 正确的 ST7789 display/panel 初始化；
- Cardputer ADV 的 GPIO/I2C 上拉和系统总线状态；
- TCA8418 keyboard 与板型映射；
- 之后才能把 WiFi/BLE 单独作为网络 lane 断言。

不能通过注入一个 fake board 值或阻塞日志来宣称通过；也不能把当前的
`Unsupported board type` 当作 radio 失败。

后续修正了 QEMU GP-SPI 面板的一个真实语义错误：此前任何 W0..W15 读取都会
返回 ST7789 panel ID，即使目标 CS 没有拉低，导致 M5GFX 的错误引脚组也能
“读到”屏。现在 panel ID 只在 panel CS 有效时返回。StickS3、AtomS3R、CoreS3
和 Cardputer ADV 的定向 UI 矩阵仍为 4/4 PASS。该修正没有把公开 CSI 固件
的 QEMU 板型结果从 14 改成 24，说明其后还有 keyboard/TCA8418 或旧版
M5Unified 自检差异，仍不能宣称该固件板级 PASS。

### AtomS3R 附加边界

官方 AtomS3R UIFlow2 库存镜像在 `esp-emu` 中未出现 probe marker，串口出现
非致命 `i2c.master` 和 WebSocket transport 错误，随后剩余时间无
`UIFLOW_NET_BOOT`/WiFi marker。该结果和 C6 console 问题不同，因为 C6
显式切到 USB-Serial/JTAG 后立即进入应用；AtomS3R 仍需单独定位板级初始化或
console。该路径本轮记录为 `NOT RUN`，不纳入 PASS。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | StickS3 UIFlow2 + ELF 构建成功 |
| transport | PASS | WiFi association、DHCP、BLE HCI/GATT write |
| device_response | PASS | guest `BLEUARTServer` 收到 host payload |
| data_behavior | PASS | `LANE_BLE_RX b'M5_LANE'` |
| visual_or_physical | NOT RUN | 不验证屏幕/实体输入 |
| 公开固件网络 | PARTIAL | BIN 下载和静态检查通过，板级自检阻塞 |
| 真机 | NOT RUN | 无硬件操作 |

## 边界与回滚

StickS3 使用临时 UART REPL 构建，是测试链配置，不是量产固件结论。源 checkout
的改动在构建后已恢复；测试镜像和 ELF 只在 /tmp 生成，不提交二进制。

Cardputer ADV 的正确修复需要板级 display/GPIO/I2C/keyboard 模型，而不是继续
把 `board type` 硬编码。当前实验性 GPIO force 尝试已撤销，QEMU 源码恢复干净。

Device Service 对同一公开 BIN 的 `generic-observe` 会话
`a474a9d7a9d341f0810acb1b050614db` 返回了结构化
`diagnosis.category=board_detection`，并保持 FAIL，而不是把板级错误归因给
WiFi/BLE。
