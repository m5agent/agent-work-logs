# esp32sim 板级问题复验

- 日期：2026-11-30
- 结果：PARTIAL
- 工作类型：issue
- 问题来源：[StackChan #223](https://github.com/m5agent/m5stack-esp-emulator/issues/223)、[Nesso N1 #216](https://github.com/m5agent/m5stack-esp-emulator/issues/216)、[Cardputer K132 #236](https://github.com/m5agent/m5stack-esp-emulator/issues/236)
- 源码版本：见 [run.json](run.json) 的原生后端、服务补丁和构建基线。
- 环境：macOS arm64 原生 esp32sim、匹配的 ROM、独立 Device Service 会话和空白初始 Flash 副本。

## 结论

StackChan 的两个原始镜像从黑屏恢复到欢迎页，点击 Start 进入下一页。Nesso N1 的两个原始 Meshtastic 镜像通过 I²C 扫描并进入 UI，A/B 可经 I/O 扩展器按下和释放。Cardputer K132 上的两个原始 Adversary 镜像识别为 K132，ADV 对照保留 ADV 识别。

## 关键证据

- [完整报告和验收边界](report.md)
- [执行身份与结果](run.json)
- [逐例证据摘要](evidence/)

## 未覆盖项

Launcher 2.6.6 仍反复触发互斥锁断言。Adversary 的外接 I²C 初始化错误可在 K132 和 ADV 上看到。运行属于 virtual-device validation，物理设备、RF 和电气行为未测。
