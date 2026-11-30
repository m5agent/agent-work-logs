# CoreS3 三组 M-Bus 模块配对

虚拟设备验证。工作台 `db2cb87807e4c33de2b10bfa54c33c7a195552ac`，esp32sim fork `e6744317f9ed015f25e213128c5edccef90886ea`，WASM `19afdf8d7386abeac1b92f5db6d94bd2317d32a1a3746ad516c62e9a245cfa22`，CoreS3 UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。每批从固定上游版本取原发送端和接收端，核对源码 SHA-256，并在同一浏览器的两个独立会话通过工作台 Run 执行。配对前没有对端帧，断开后没有新的帧，各组 Stop 后返回 0 Worker。

| 模块 | 原程序可见结果 | 控制器 |
| --- | --- | --- |
| CC1101 | 接收端显示 Hello M5 - 1，前一个包为 Hello M5 - 0 | M-Bus SPI CS5、GDO0 GPIO7、GDO2 GPIO10 |
| LoRa868 V1.2 | 接收端显示 hello M5 1/2，RSSI −45、SNR 8.0 | M-Bus SPI CS1、BUSY GPIO2、DIO1 GPIO10 |
| LoRa1262 | 接收端显示 Module LoRa1262 1/2，RSSI −45、SNR 8.0 | SPI CS0、BUSY GPIO2、DIO1 GPIO14，I²C 0x74 的 G2/G3/G5 连接复位、天线开关、电源 |

六份原码另用未挂模块会话运行。分别观察到 CC1101 芯片版本 0xFF、LoRa868 V1.2 BUSY 超时、LoRa1262 M5IOE1 0x74 未找到，均回收 Worker。初次 LoRa1262 挂接仍超时，修正 M5IOE1 引脚编号从 1 开始的寄存器映射后，两端通过。浏览器配对检查会话配对码、协议和信道配置，物理 RF、测距和真实 RSSI 未测。

## 回归

Release workspace 2073 条通过，两条 Clippy、四组 sentinel、CoreS3 15/15、ADV 11/11。Tab5 25 PASS、1 既有扬声器文档错误、2 条缺少独立原例程。Host 平台 2605 条，11 跳过，浏览器契约、四个验证器和 PR 范围通过。Cardputer ADV 原 CAP 三组通过，DoF 原例程与未挂接对照 10 条通过。第一次 ADV 预览少了用于发布的 QEMU 打包夹具，预设隐藏。使用同一 esp32sim WASM 和完整静态导出重新执行三组后通过。

正式 Pages 复跑另记。 [原码、串口、画面摘要和回收证据](evidence.summary.json)
