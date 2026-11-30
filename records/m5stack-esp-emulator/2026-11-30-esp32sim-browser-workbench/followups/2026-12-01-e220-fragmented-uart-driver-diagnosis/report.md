# CoreS3 LoRa E220-433 接收端诊断

浏览器 WASM 虚拟设备验证。使用 CoreS3 UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，本地工作台候选 `2344113aab3536e72a5e0cf11ceb82900e05bff2`，fork 候选 `c57ab887c551027592cf3e1f045a12693d217b92` 和 WASM `5976706aa55d88e74840397daa4cdce8cf18e6eefd9d55b7b7db151c77f3a32b`。原发送端 SHA-256 `320eab6bf7dd98a0637280b1958b0b7b970f0dec6e9b1578a40dbd4bdb450388`，原接收端 `52eff20a4c4312f7f85f53d6721ed11373ee14399de2bdddbd57e9f026b3212f`。两个来宾通过自己的 Port C UART1 运行，发送端的地址和信道为 0x9999、0，接收端接受两帧以上数据。

原接收端串口打印从 lo M5 开始的短片段，后续有超过 100 字节的零填充。v2.5.3 驱动的第 223 行累加长度，每次读取仍从同一缓冲区开头覆盖。第 227 行用累计长度截取。因此跨多次读取的原串口结果不是完整帧。v2.5.4 的对应源码仍使用这一读取方式。[v2.5.3 驱动第 223 行](https://github.com/m5stack/uiflow-micropython/blob/db526eccc003335a89c3237112fcf2d1eb2d0904/m5stack/libs/unit/lora_e220_433.py#L223) · [v2.5.4 对应行](https://github.com/m5stack/uiflow-micropython/blob/509a67aadb66b16f6c0e684f87fed178982c4686/m5stack/libs/unit/lora_e220_433.py#L223)

独立控制组保留原发送端，只让另一来宾按顺序向缓冲区追加真实 UART1 读出的字节。其 200 字节读回与浏览器送往 UART1 的帧负载逐字节一致，含 17 个 Hello M5。配对前和断开后无新帧。控制组两次 Stop 后 Worker 数为 0。该结果将原接收端定位为目标固件 API 缺陷。当前接收端示例未达完整功能验收，候选仍为本地验证。实机和物理 RF 未执行。

[逐条摘要](evidence.summary.json)
