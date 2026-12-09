# Tab5 DSI RX 与 NanoC6 802.15.4 合并版原生验证

2026-12-09，report，虚拟设备验证 PASS。平台提交 739d85c02f89dbee3ccd302e69eeb4e394b45709，运行时提交 99908ab011ba83f4f18d78b95440dd5b31397437，环境为 macOS arm64。

隔离 Device Service 验证了四款设备。Tab5 达到原版 UIFlow2 v2.5.5 主屏，NanoC6 原版固件完成 Zigbee 栈初始化，CoreS3 输出彩色帧，Core P4X 通过 Joystick2 寄存器读取。每例先取证，再用 purge=0 停止并核对租约清零。

- [运行与复现报告](report.md)
- [结构化记录](run.json)
- [原生来宾证据摘要](evidence/native-guest-summary.json)
- [Pages 版本比较](evidence/pages-comparison-summary.json)

浏览器来宾复跑、NanoC6 配对、射频与实物测试均为 NOT RUN。[Tab5 变更](https://github.com/m5agent/m5stack-esp-emulator/pull/441) · [NanoC6 变更](https://github.com/m5agent/m5stack-esp-emulator/pull/442)
