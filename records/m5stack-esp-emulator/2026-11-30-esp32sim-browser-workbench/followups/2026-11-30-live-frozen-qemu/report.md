# 正式文档跨站工作台复验

浏览器 WASM 虚拟设备验证。使用正式 [Pages 生产运行 46380197588](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46380197588) 和 [发布版本](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261130-12ace971)。工作台提交为 `12ace97176f1fd3138a7dbcfa675f41d811ab4ca`，从 HTTPS 回读的站点清单 SHA-256 为 `d17137ae744585c054668f498b4d0267f8f9ee64f90c7238ed6e9850fc43b62f`。esp32sim fork 为 `95c38ee42a52d3523b1e11aae1b9506383a16d39`，WASM 为 `6231182b233dc5a560af56b5fe0364b5980ab0a1bb532d4e8a8cd2670ca16e3c`。冻结 QEMU Xtensa WASM 的回读 SHA-256 为 `8067a6b8d599f81bfe454da0318377fcb783c8ee4198fc69d3a042c1311d2c1e`。

在 Chrome `158.0.8127.37` 加载两份捆绑固定镜像的示例。CoreS3 固件为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，Cardputer-ADV 固件为 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`。分别导航到两张正式 M5Stack 文档页，并在浏览器中插入带 `allow="cross-origin-isolated"` 的跨站 iframe。两张父页均报告 `crossOriginIsolated=false`、`SharedArrayBuffer` 未定义。该复验使用正式文档的现有 HTTP 响应和 CSP。

- esp32sim 预设在两个 iframe 内均取得 `M5_UIFLOW_WORKBENCH_READY`，分别执行触摸坐标和 ADV 键盘原例程。CoreS3 冷启动 15,958 ms，触摸输入后 103 ms 观察到来宾结果。ADV 冷启动 14,378 ms，按键后 37 ms 看到原例程串口。两台回收各自 Worker，同页面的新标签页入口以同一固定固件启动和停止。
- 显式 `engine=qemu-wasm` 复验 #277。两个子页都收到 Service Worker 提供的 `Document-Isolation-Policy: isolate-and-require-corp`，报告 `crossOriginIsolated=true` 并提供 `SharedArrayBuffer`。Xtensa WASM HTTP 200，来宾启动标记通过，CoreS3 的触摸改变实际帧，ADV 通过真实键盘输出 `a`。两次中断均获确认，每台 Stop 均将一个引擎 Worker 和五个 pthread Worker 回收到零。

生产门禁 45 项必需检查通过。诊断 45 PASS、2 FAIL，冻结 QEMU 的 StickC Plus SE heartbeat 与 CoreS3 stock PIR 仍记录在生产回执。这两项使用其各自的诊断用例。实机未执行。

[两条浏览器路径的机器摘要](evidence.summary.json) · [浏览器 UART 工作台](https://github.com/m5agent/m5stack-esp-emulator/pull/298) · [冻结 QEMU 文档隔离](https://github.com/m5agent/m5stack-esp-emulator/pull/277)
