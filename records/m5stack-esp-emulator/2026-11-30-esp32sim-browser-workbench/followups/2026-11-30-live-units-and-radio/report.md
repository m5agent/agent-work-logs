# 正式 Pages 的 CoreS3 Unit 和 ADV CAP 配对复验

浏览器 WASM 虚拟设备验证。正式 [Pages 生产运行 46405238255](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46405238255) 部署工作台 `0655cb3e84e9e7d45a768c2c7aea13494efceec8`。HTTPS 回读清单 SHA-256 为 `b2fe8319ef84404eeb0b5a8ce68fdbaf1b942fd8cf97b966b82b8f2a728cd93b`，esp32sim fork `d426316db1d8fee9ddbc859d2b39c3877e567235`，WASM `282058131afb75cb9b99518fedd489ab6a616f0e8c6fe5e9c96b9989725327bf`。六份官方 ADV Python 及有关工作台资产逐件核对。第一次拉取较大的冻结 QEMU Xtensa WASM 两次超时，重试共用输出管道导致校验失败。改用独立输出缓冲后回读取证通过。

- CoreS3 Ultrasonic-I2C 原固件 `0bb888aeb6fdde9200b7f81ab15ea314d75303ed6917aea58ff2a507c195e221`。正式工作台距离控件变化 1000→321→1777 mm，来宾的 Port A I²C 数据与 LCD 对应。重新开始恢复 1000 mm，输入命令计数为零。
- CoreS3 Relay 原固件 `a645e2a79947a01227c69ee565545838722ef0ebd7805d15705039bddcef84ca`。两次触摸来宾屏幕 `(144,122)`，Port B GPIO 和画面从 Open 到 Closed 后回到 Open。控制器记录低、高、低与两个跳变。两种 Unit 各调用工作台 Stop，Worker 均由一降到零。
- Cardputer-ADV UIFlow2 v2.5.3 工作台固件 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`。同源双标签页通过产品配对控件运行 CC1101、LoRa1262 和 LoRa868 的六份原例程。CC1101 收端实际读出七笔有序数据，屏幕显示 `RX:7 CRC:0` 和 `CC1101, SEQ=7, Hello`。两组 LoRa 均通过发送端键盘输入 `ray`，接收端画面显示该载荷。每组在配对前与断开后均观察到隔离，Stop 回收两个 Worker。

原 208 行矩阵按六个精确源码摘要更新，18 条有定向功能通过、33 条只有启动或画面烟测、133 条缺附件控制路径、12 条缺可控对端、6 条缺输入或资源判据、6 条为原源码或目标固件 API 缺陷。133 条附件路径包括 93 个 Unit、37 个模块、两个 ADV CAP GPS 及一个 IoT 例程。两份 Arduino 原 Unit 固件、Dual Kmeter Blockly 和原矩阵分开统计。当前正式交付包含这些已复验路径。原矩阵还有待验证的控制器和可控对端，#255 保持开放。实机和物理 RF 未执行。

[实际来宾、控制器、帧和矩阵计数](evidence.summary.json) · [#310](https://github.com/m5agent/m5stack-esp-emulator/pull/310) · [原 208 项明细](https://github.com/m5agent/agent-work-logs/blob/8ab4206225a883e0999a26b67af5c68dd968deb2/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-example-matrix/report.md) · [前一版正式站的 Kmeter、相机和图片](https://github.com/m5agent/agent-work-logs/blob/e00b2f7f8ac60fec687515c45fbe83dd766ddb1f/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-live-example-fixtures/report.md)
