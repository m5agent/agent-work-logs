# 正式 Pages 的 CoreS3 文档例程资源

浏览器 WASM 虚拟设备验证。[生产运行 46380197588](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46380197588) 的正式站点回读清单 SHA-256 为 `d17137ae744585c054668f498b4d0267f8f9ee64f90c7238ed6e9850fc43b62f`，工作台提交 `12ace97176f1fd3138a7dbcfa675f41d811ab4ca`，fork `95c38ee42a52d3523b1e11aae1b9506383a16d39`，esp32sim WASM `6231182b233dc5a560af56b5fe0364b5980ab0a1bb532d4e8a8cd2670ca16e3c`。本轮来宾使用 CoreS3 UIFlow2 v2.5.3 工作台固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。

- Dual Kmeter 用官方 Blockly Code Preview Python `6765c65ac5e3a6219d762fe2cbc4639301714719646a79b115cc794e2b44fb37`。正式工作台选择附件后，地址 0x11 的设备经 M-Bus GPIO12/GPIO11 返回数据。LCD 依次显示 23.5、−12.34 和 87.65，空总线对照得到 `OSError: 259`。两次 Stop 回收各自 Worker。 [Dual Kmeter PR #307](https://github.com/m5agent/m5stack-esp-emulator/pull/307)
- Camera Display、QR 扫描、人脸检测和识别四份 Python 保留原始源码摘要。经工作台图片输入，通过 GC0308 和 DVP 送入来宾。Display 改变实帧，QR 输出 `M5-SIM-QR-255`，检测出现人脸框和关键点，识别经虚拟 GPIO9/GPIO8 控制得到串口 `similarity: 1.0000017`。每次 Worker 均回收。 [Camera PR #305](https://github.com/m5agent/m5stack-esp-emulator/pull/305)
- 两份原绘图与 M5UI Image 例程分别从固定 M5Stack 官方来源由浏览器导入 `default.png` 及 `uiflow.jpg`、`uiflow.png`。官方 HTTP 请求、LittleFS 文件摘要、实际来宾帧变化与 Worker 回收均通过。 [图片资源 PR #303](https://github.com/m5agent/m5stack-esp-emulator/pull/303)

此轮复验覆盖原 208 项矩阵的六条源码以及另一个 Blockly 例程。其余矩阵的控制器、网络对端和源码缺陷状态保留原判定。[208 项矩阵](https://github.com/m5agent/agent-work-logs/blob/8ab4206225a883e0999a26b67af5c68dd968deb2/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-example-matrix/report.md) 的两个 Widget Image 例程还有独立素材及网络限制。#310 的 Relay、Ultrasonic-I2C 和三组 ADV CAP 配对等待后续发布的正式站复验。实机未执行。

[正式站的源码摘要、输入、帧和清理](evidence.summary.json) · [另外两份 Widget Image 的控制样本](https://github.com/m5agent/agent-work-logs/blob/d85a710aa32b61356228bd6e0fcadee845e9ce4c/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-widget-image-resource-controls/report.md)
