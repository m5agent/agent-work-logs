# CoreS3 与 Cardputer-ADV 原例程矩阵复跑

浏览器 WASM 虚拟设备验证。按 #255 的原始 208 行清单复核 Python 摘要，全部送入真实来宾 REPL。CoreS3 固件为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，Cardputer-ADV 固件为 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`。默认测试内核 fork `c2329ebeb1f0a258eedecbab0dac7390aa31987f`，WASM `e9c99a3addf8f57a9c62ed59a89fba932061e1a272ac267c5bebf62101b6991d`。

| 结果 | 数量 |
| --- | ---: |
| 实际输入、资源装配或数据路径附有复验 | 12 |
| 来宾启动/帧烟测 | 33 |
| 需要附件控制器挂接和功能验收 | 139 |
| 需要本地可控对端 | 12 |
| 需要输入或结果判据 | 4 |
| 需要文件或资源结果判据 | 2 |
| 原源码或目标固件 API 缺陷 | 6 |

157 个补跑为诊断性运行，其中 140 个需要附件路径。原始出错的四个源码变体经同镜像验证，ADC、Pin 与 WDT 使用实际 `machine` 导入，UART 将整数编码为字节并经 UART1 传入 `M5_LOOPBACK`。原始四个网络示例中，Modbus TCP 无目标路由，HTTP 与两种 MQTT 无可用 DNS/应用对端。WLAN STA 原例程在未启用 STA 时配置失败，预先启用后观测了 34 个 802.11 帧并完成关联，原例程曾在关联完成前访问 RSSI 后抛错。CC1101 NFC 原例程传入目标固件拒绝的 `chip` 参数。

三项原无帧变化的 Camera Display、二维码和人脸检测经过工作台本地图像输入复跑。相机帧由 GC0308 经 DVP 送入来宾，原例程分别显示画面、`M5-SIM-QR-255`、人脸框与五个关键点。人脸识别额外用 GPIO9/GPIO8 送入 Dual Button 的两次按键，原例程串口输出 `similarity: 1.0000017`。非零音频采集及图片文件 SHA 的详情见摘要。原 Speaker 波形与浏览器 PCM 另有回放对照。

## Dual Kmeter 候选

在独立 esp32sim 候选 `7bd924f90c6a259bdf1a7df9064d0aabc814897a`、WASM `2ed014d6aef8309ad309b05352f846dd7c3a7d486050fc5f9341099b858b8bea` 上，用同一 CoreS3 固件和官方 Blockly Code Preview Python `6765c65ac5e3a6219d762fe2cbc4639301714719646a79b115cc794e2b44fb37`。工作台测试入口将附件板型传给现有 Worker，构造 GPIO12/GPIO11 上的 I²C 地址 0x11。原来宾屏幕显示 23.5、-12.34、87.65。空总线对照保留 `OSError: 259`。两次均回收各自 Worker。候选运行来自单独本地静态站，正式工作台集成、原始射频对端、其他附件以及物理数据面未测。

## 复验

从原逐条清单读取对应固定 Python 摘要和板型。使用 `platform/tools/build_public_site.py` 导出原工作台，加载上述 firmware SHA。每条 fresh boot 并通过真实编辑器 Run 投递原字节。保留输出、帧摘要、必要控制器输入和 Worker 回收事件。缺附件的一次启动只登记缺的控制路径及客体诊断。图片素材来自官方 `uiflow-micropython@a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`。人脸测试图像取自 scikit-image v0.25.2 的 NASA astronaut 公共样本，二维码载荷见上。

[前半矩阵](matrix-part-1.summary.json) · [后半矩阵](matrix-part-2.summary.json) · [定向运行](targeted.summary.json) · [总数](run.json)
