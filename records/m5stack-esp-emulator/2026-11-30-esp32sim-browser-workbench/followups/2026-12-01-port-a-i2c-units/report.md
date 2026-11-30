# CoreS3 Port A 三个 I²C Unit

虚拟设备验证。工作台 `8e3d0b0c8071a1b2ad6c9369296d7e28541284e9`，esp32sim fork `ffd7092ccf55f0a9a6005c1479d505b5e43479b1`，WASM `454745a0cf2f374767439e15efd161afd65910a181bbd1229cf2ea3979e927ea`，UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。从固定上游版本读取三份原例程，经工作台 Run 执行，核对 SHA-256。每个会话只挂接所选附件。

| 例程 | 来宾输入和实际输出 |
| --- | --- |
| ByteSwitch | I²C 0x46，位图 255 → 245 → 160 → 255，屏幕位值随开关更新。来宾发出 131 个写入字节，覆盖指示灯和通道颜色。 |
| Step16 | I²C 0x48，编码器 0 → 12 → 7 → 0，原例程显示相应数值。来宾写入亮度 80 与 RGB 0x3333ff。 |
| NCIR2 | I²C 0x5A，25.5 → −20.5 → 41.75 → 25.5 °C，原例程显示温度及 10/45 °C 阈值。 |

不挂件再跑同一原例程，分别观察到 OSError 261、Step16 未找到、NCIR2 未连接。三份源程序各做越界输入拒绝对照。六个会话 Stop 均回收 Worker。第一轮 NCIR2 截图取得过早，后续轮次等待下一次真实 I²C 采样并确认屏幕上的负温度。

Release workspace 2075 条通过，两条 Clippy、四组 sentinel、CoreS3 15/15、ADV 11/11。Tab5 25 PASS、1 既有文档错误、2 缺少独立原例程。Host 平台 2605 条，11 跳过，浏览器契约、四个验证器和 PR 范围通过。CoreS3 M-Bus 与 ADV CAP 各三组跨会话配对回归通过。

正式 Pages 复跑另记。 [原码、帧摘要、I²C 和回收证据](evidence.summary.json)
