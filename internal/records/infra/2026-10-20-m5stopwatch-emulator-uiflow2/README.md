# M5StopWatch-Emulator UIFlow2 全链路可行性调查

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`infra_baseline`
- 问题来源：用户要求调查桌面项目 `M5StopWatch-Emulator` 的实现方式、模拟范围，以及是否能支持 UIFlow2 烧录、运行、UI 预览和自动测试
- 源码版本：
  - `M5StopWatch-Emulator`：无 Git 仓库；关键文件 SHA256 见 `evidence/project-inventory.txt`
  - `espressif/esp-emulator @ 017d587c590abee41488abaa43dffeb867694ade`
  - UIFlow2 源码分支：`m5agent/uiflow2-fixes-20260922`
- 环境：macOS Apple Silicon、`esp-emu 0.49.0`、WASM 版相同版本、Playwright headless Chromium、`esptool 5.6.0`

## 结论

项目采用“真实 ESP32-S3 WASM 内核 + 浏览器外设模型 + 固件侧 HAL 垫片”的实现，现有移植固件已经能完成启动、实时画面回传、按键/触摸/IMU/电池/音频交互和 headless 自动测试。

UIFlow2 全链路不是现状即可直接使用，但技术上可分阶段实现：

- **已证明**：原生 S3 仿真器可通过真实 `esptool` 协议写入并校验 16 MB 完整 UIFlow2 镜像。
- **已证明**：启用 UART REPL 的 UIFlow2 源码构建可在仿真器中执行 MicroPython，并可通过 UART0 raw REPL 下发/执行代码。
- **已证明**：浏览器移植版可以按帧读出固件画面并自动注入输入。
- **未完成**：官方 UIFlow2 StopWatch v2.5.3 bin 未修改时不能完成板级初始化，显示为黑屏且无帧。
- **未完成**：UIFlow2 的 M5PM1/M5IOE1/CST820/BMI270/RX8130/ES8311 HAL 尚未接入该仿真器，因此 `M5.getDisplay(0)` 为 `0×0`。
- **未完成**：UIFlow2 官方 IDE 的 Web Serial 尚未接入虚拟端口。

最终建议：保留 WASM 作为 UI/交互预览内核，增加一个本地设备控制器承接真实 `esptool`/raw REPL；为 UIFlow2 增加 `M5EMU_PORT` 条件编译构建，复用现有 `m5emu` 共享 framebuffer 和 UART 注入协议。

## 关键证据

- 官方 UIFlow2 v2.5.3 镜像：16,773,120 B，SHA256 `99d6482b…e7f8d`
- 本地 UIFlow2 源码构建：16,773,120 B，SHA256 `e0dd917a…6f523`
- 官方 bin 在 WASM：30 秒 `frames=0`，持续停在 I2C 初始化错误
- 本地源码构建：输出 UIFlow2 v2.5.3 banner、`WiFi initialized`；UART raw REPL 返回 `RAW_REPL_OK micropython 0 0 True True`
- 原生 S3 下载模式：`esptool` 检测到 16 MB Flash，完整写入 16,773,120 B，哈希校验通过，写入耗时约 13.2 秒
- 移植版 UserDemo：首帧约 `0.565 s`；A+B 回主页后帧号增加 95；无页面错误
- 截图：`evidence/userdemo-guide-device.png`、`evidence/userdemo-interactive-device.png`
- 失败截图：`evidence/uiflow2-official-wasm-30s.png`

## 文件

- `report.md`：完整架构、验证与实施路线
- `run.json`：结构化记录
- `evidence/static-analysis.md`：源码路径与关键机制
- `evidence/uiflow2-web-protocol-summary.md`：官方 Web IDE 传输层分析
- `evidence/`：启动日志、REPL、esptool、截图和固件哈希
- `code/`：最小复现脚本

## 未覆盖项

- 未修改 UIFlow2 源码，未构建 `M5EMU_PORT` 版 UIFlow2 StopWatch。
- 未实现或验证 UIFlow2 UI 在仿真器中的实际画面。
- 未实现 Web Serial polyfill/虚拟串口，因此官方 UIFlow2 IDE 的“一键烧录/运行”仍是 `NOT RUN`。
- 未执行色彩、字体、刷新率、功耗和总线时序精度验证。
- 未使用真机重验本次新增的仿真器路径；本次结论只描述仿真和协议能力。
