# CoreS3 MAX3421E USB Module 原例程

虚拟设备验证。工作台 `2916e64c2d004e4a9e0da1dba6a24bac603129f6`，esp32sim `95b970d526e7335188c3ea237819f7c7e1bcb089`，WASM `4334bf30887813dbfb1cdd28ac27ccba914a987f2bf54693bb39f159f73ffeff`，CoreS3 UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。官方 GPIO 与鼠标两份 Python 原文件经工作台 Run 执行，源码固定且 SHA-256 与发布路径相符。挂件使用 M-Bus SPI，CS 在 GPIO1，IRQ 在 GPIO10。

- GPIO 原例程通过 SPI 读入 21 和 10 两种位图，串口分别输出 `[1, 0, 1, 0, 1]` 与 `[0, 1, 0, 1, 0]`。原程序还将 5 位输出周期切换为 31 和 0，SPI 计数增加。
- 鼠标从未连接开始。连接后原来宾枚举 boot mouse 与 endpoint 1，串口报告左键、右键及位移 `(-9, 5)`、`(12, -6)`。两次操作共四个按下或释放 HID 报告，画面三个帧摘要不同，断开后模块状态回到未配置。
- 未挂模块的原码会话拒绝附件命令；GPIO 读数保持全高，鼠标没有匹配报告和移动。四个会话 Stop 均回收 Worker。
- 键盘原例程的 v2.5.3 配置描述符解析问题单独复现与归档，未进入工作台预设。 [复现与对照](https://github.com/m5agent/agent-work-logs/blob/172c5e83e248b07a23feb3fd9803795958a56dba/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-12-01-usb-keyboard-buzzer-firmware-diagnoses/report.md)

Release workspace 2077 条通过，两条 Clippy、四组 sentinel、CoreS3 15/15、ADV 11/11。Tab5 25 PASS、1 既有文档错误、2 缺少独立原例程。Host 平台 2605 条，11 跳过，浏览器契约、四个验证器和 PR 范围通过。ByteSwitch、Step16、NCIR2 的原例程及负控 6 条回归通过。

正式 Pages 复跑另记。 [逐条原码、控制器、串口和帧摘要](evidence.summary.json)
