# Dual Kmeter 浏览器适配与合并运行时

浏览器 WASM 虚拟设备验证。工作台提交 `bdef082e857695f0523b359f271f99414f96aecc` 基于 `fcc6761410b7622a48b46a0938160b5a05e95992`。从 fork tag `m5-milestone-issue-fixes-20261130` 和远端 `m5/main` 复读同一提交 `95c38ee42a52d3523b1e11aae1b9506383a16d39`。使用固定 Rust 1.99.1 重新构建，WASM SHA-256 为 `6231182b233dc5a560af56b5fe0364b5980ab0a1bb532d4e8a8cd2670ca16e3c`。运行时清单发布 `m5stack-cores3+dual-kmeter` 可选板型。

- 在 CoreS3 工作台选择 Dual Kmeter 预设。载入官方 Blockly Code Preview Python `6765c65ac5e3a6219d762fe2cbc4639301714719646a79b115cc794e2b44fb37`，组合固件为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。正常工作台将可选板型传给 Worker，并将两次温度输入送入同一 I²C 外设。两个 Worker 回执为 `ok=true`。原程序在地址 `0x11` 读取，RGB565 屏幕给出 `23.5`、`-12.34`、`87.65`。编辑器中断获确认。
- 使用同一固件和 Python 跑普通 CoreS3 会话。Worker 使用 `m5stack-cores3`，同一来宾读取空总线得到 `OSError: 259`。两次运行各回收 Worker。原 CoreS3 与 ADV 跨站编程预设也通过相同锁定运行时的启动、按键或触摸、独立标签页和回收回归。
- Python 3.12 平台套件执行 2,600 项，跳过 11 项。Node 合约、四项生成验证器和 PR 范围通过。使用本地静态导出及 Chrome，正式 Pages 和实体设备在此记录中未执行。#255 的其他附件与受控对端由矩阵跟踪。

复验使用 `platform/tools/bootstrap_browser_runtime.py` 从上述 Git 对象以固定 Rust 工具链构建，将结果和冻结 QEMU/C61、LittleFS 一起交给 `platform/tools/build_public_site.py`。用正常工作台加载同一例程，观测 Worker 创建板型、温度应答及实际屏幕。摘要保留固件、源码和模拟器产物的 SHA-256 并省略本地路径。

[运行摘要](run.summary.json) · [fork tag](https://github.com/m5agent/esp32sim/tree/m5-milestone-issue-fixes-20261130) · [矩阵门禁 #255](https://github.com/m5agent/m5stack-esp-emulator/issues/255)
