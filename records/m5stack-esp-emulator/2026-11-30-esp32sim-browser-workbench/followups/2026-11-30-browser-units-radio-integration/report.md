# CoreS3 Unit 与 ADV CAP 工作台集成复验

浏览器 WASM 虚拟设备验证。工作台候选 `bf59c74f9339a3eb5a83b21864a31f9594894dfd` 基于 `12ace97176f1fd3138a7dbcfa675f41d811ab4ca`，以 fork 标签 `m5-milestone-browser-units-radio-20261130` 固定到 `d426316db1d8fee9ddbc859d2b39c3877e567235`。本地导出清单 SHA-256 为 `7c2bfe9b6e42470731a338cd877f5b2a5a08aae3c91c81c2fde8f0ba3a8beaa9`。运行 WASM SHA-256 为 `282058131afb75cb9b99518fedd489ab6a616f0e8c6fe5e9c96b9989725327bf`。工作台模块和来源清单均作导出回读，直接比对源码和导出摘要。

原版 Ultrasonic-I2C 镜像 `0bb888aeb6fdde9200b7f81ab15ea314d75303ed6917aea58ff2a507c195e221` 通过工作台的 Port A 距离控件经 I²C 和来宾 LCD 复验 `1000 → 321 → 1777` mm。复跑从初始 1000 mm 开始，模型没有继承任何控件输入。原版 Relay 镜像 `a645e2a79947a01227c69ee565545838722ef0ebd7805d15705039bddcef84ca` 接收两次实际 LCD 触摸，Port B GPIO 电平低、高、低与画面同步。各次停止后 Worker 已回收。

同一导出中，Cardputer-ADV UIFlow2 工作台固件 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd` 运行六个未改动的官方例程。CC1101 的收端由真实 SPI FIFO 接收七笔数据。LoRa1262 和 LoRa868 分别由发送端键盘键入 `ray`，接收端实际读取该载荷并刷新画面。每轮在配对前和断开后都观察到隔离，两端的 Worker 从两个降到零。完整源摘要、配对配置和来宾帧见机器记录。

Python 3.12 平台套件执行 2,601 项，11 项跳过。Node 浏览器合约、四个生成验证器、PR 范围和差异检查均通过。设备真机、物理 RF 与正式托管路径未执行。该集成只覆盖 #255 的配对和附件子项。

[合入候选的帧与控制器摘要](evidence.summary.json) · [fork 复跑与原生门禁](https://github.com/m5agent/agent-work-logs/blob/6ac9880213a8dcfca1f3de9037c768c3de7e8d98/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-adv-cap-radio/report.md)

PR #310 的四个 GitHub 检查全部通过。合并提交 `0655cb3e84e9e7d45a768c2c7aea13494efceec8` 的文件树与本地验证的候选逐字节一致。该提交等待下一次正式 Pages 发布。
[合入记录](https://github.com/m5agent/m5stack-esp-emulator/pull/310)
