# M5StopWatch-QEMU 与浏览器模拟器对比

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`report`
- 对象：`zqqf16/M5StopWatch-QEMU @ 32d86576e783988fef1a489cb362dfda92a7aeda`、`v0.1.0`
- 对照：当前 `esp-emulator` 多设备平台与 StopWatch 浏览器参考运行时
- 环境：macOS Apple Silicon、QEMU Darwin-arm64 release、Playwright/浏览器对照

## 结论

- 从**自动化基础设施**看，QEMU 版更方便：原生进程、HTTP/QMP API、UART SSE、按键/触摸注入和 `screendump` 都不需要浏览器 DOM，也不需要固件侧共享内存协议。
- 从**固件保真度**看，QEMU 也更接近真实设备：它建模了 QSPI/CO5300、I2C、GPIO、PSRAM 和板级器件，UserDemo 未修改即可运行。
- 从**多型号管理**看，当前平台更方便：已有 14 个设备 profile、统一目录、官方实物壳和设备中心接口；QEMU 当前只有 StopWatch 一个 machine。
- **关键阻塞**：QEMU 实测官方 UIFlow2 StopWatch v2.5.3 只到 ROM 入口，未进入二级 bootloader；官方 UserDemo 则可以完整启动并显示 UI。因此现在还不能把 QEMU 直接作为 UIFlow2 UI 自动化后端。
- **推荐结论**：以 QEMU 作为 StopWatch/UIFlow2 的高保真执行后端候选，以当前平台作为设备目录、外壳、自动化和设备中心前端；在 QEMU 修复 UIFlow2 启动前，不应替换现有参考运行时。

## 关键证据

- QEMU + 官方 UserDemo：466×466 PNG 正常出图，`evidence/qemu-userdemo-guide.png`
- QEMU + 官方 UIFlow2 v2.5.3：ROM-only，黑屏，`evidence/qemu-uiflow2-black.png`
- QEMU UserDemo 串口：`evidence/qemu-userdemo-serial.log`
- QEMU UIFlow2 串口：`evidence/qemu-uiflow2-serial.log`
- QEMU 自动化实测：`evidence/qemu-automation-metrics.json`
- 源码和接口分析：`evidence/source-analysis.md`
- 对比矩阵：`evidence/target-comparison.md`

## 未覆盖项

- 未定位 QEMU 中 UIFlow2 ROM-only 停滞的根因。
- 未验证 UIFlow2 在 QEMU 中能否通过 REPL 下发用户代码。
- 未验证动画场景下 `screendump` PNG 编码的持续帧率。
- 未扩展到 StopWatch 之外的任何 M5Stack machine。
- 未将 QEMU 接入当前多设备平台。
