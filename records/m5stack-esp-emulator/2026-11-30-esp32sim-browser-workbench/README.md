# esp32sim 浏览器工作台 UART、ADV 键盘与 CoreS3 音频

- 日期：`2026-11-30`
- 结果：`PARTIAL`（本地浏览器虚拟设备验证）
- 工作类型：`code_change`
- 问题来源：[#242](https://github.com/m5agent/m5stack-esp-emulator/issues/242)、[#245](https://github.com/m5agent/m5stack-esp-emulator/issues/245)、[#248](https://github.com/m5agent/m5stack-esp-emulator/issues/248)、[#255](https://github.com/m5agent/m5stack-esp-emulator/issues/255)、[#271](https://github.com/m5agent/m5stack-esp-emulator/issues/271)
- 源码版本：`m5agent/m5stack-esp-emulator @ 8f28317b2ec67e7ea08f04ed1837ceed689e6b84`
- 环境：macOS ARM64、Chrome、隔离的静态导出。运行时见 [run.json](run.json)。

## 结论

修复 esp32sim WASM 工作台的 UART raw-paste、嵌入预设与独立打开入口、ADV Delete 键及 CoreS3 音频素材的 microSD 挂接。CoreS3、ADV 精确 UIFlow2 镜像在无共享内存的跨站 iframe 内运行、中断和再次运行。ADV 精确 Arduino Display 和 Keyboard 原版、CoreS3 Mic 原例程均产生可验证的来宾输出。

## 关键证据

- [跨站工作台与新标签页](evidence/embed.summary.json)
- [ADV 原版显示及键盘](evidence/adv-arduino.summary.json)
- [ADV 原始 UIFlow2 文档键盘例程](evidence/adv-uiflow.summary.json)
- [CoreS3 原版音频](evidence/audio.summary.json)

## 文件

- [完整报告](report.md)
- [结构化身份与检查](run.json)
- [复现代码](code/README.md)

## 未覆盖项

正式 Pages 新版、真机、原始 Speaker 公开分发、原 WAV SD 种子和完整文档附件矩阵仍待验收。
