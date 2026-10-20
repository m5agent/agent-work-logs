# ESP-Emulator 全量 UIFlow2 虚拟主机矩阵

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：内部多主控虚拟设备和 UIFlow2 UI 自动测试需求
- 源码版本：`esp-emulator @ f6faee8`（基于 `27851cb`）
- 环境：macOS ARM64、QEMU 9.2.2 的 ESP32-S3/LX6 与独立 ESP32-C6 后端、官方 UIFlow2 v2.5.3、QMP screendump/input-send-event、esp-emu 0.49.0（仅 Tab5 阻塞复核）

## 结论

已把有屏 ESP32 设备收敛到同一套设备矩阵与回归入口。最终结果为
`12 PASS / 0 FAIL / 2 BLOCKED`：

- 9 台 ESP32-S3：StopWatch、StickS3、AtomS3R、CoreS3、Cardputer-ADV、
  StamPLC、StackChan、PaperColor、PaperMono；
- ESP32-C6：Nesso N1 显示/触摸，NanoC6 USB-Serial-JTAG console；
- ESP32 LX6：Core2 显示/触摸。

每个有屏 `PASS` 都要求目标分辨率首帧非空、输入注入后规范像素变化，并输出
`before.png`/`after.png`。Nesso N1 原先的逐行伪影已定位为测试工具错误：
QEMU 的 135 像素 RGB PPM 每行按 4 字节对齐到 408 字节，旧读取器按 405
字节紧凑读取，导致画面逐行错位；面板 framebuffer 本身正常。

Tab5 仍为 `BLOCKED`：官方 UIFlow2 v2.5.3 在 esp-emu 0.49.0 的 P4 ROM
阶段和直达应用阶段都访问 `0x19` 触发总线错误，切换 P4 eFuse `1.0/1.1/3.0`
结果相同；公开后端还缺少 MIPI-DSI/ST7121 显示与触摸模型。

CardputerZero 不属于 ESP32 固件目标，继续按独立 Linux ARM64 后端登记。

## 关键证据

- 汇总：`evidence/matrix-summary-redacted.json`
- 总览图：`evidence/device-matrix-contact-sheet.png`
- 每台设备：`evidence/screenshots/<device>/before.png`、`after.png`、`serial.log`
- 全量命令输出：`evidence/logs/*.stdout`、`*.stderr`
- NanoC6 串口：`evidence/screenshots/nanoc6/serial.log`
- Tab5 阻塞日志：`evidence/logs/tab5.stdout`、`tab5.stderr`

文本证据仅统一了换行符并去除行尾空格，没有修改日志内容。

## 文件

- `report.md`：根因、实现、执行和边界
- `run.json`：结构化记录
- `evidence/`：矩阵汇总、截图、串口和命令输出
- `patches/`：本轮没有新增 QEMU 补丁
- `code/`：不适用；测试矩阵保留在源码仓库 `tests/uiflow2/`

## 未覆盖项

- 所有结果均为仿真验收，未做真实硬件复测；
- 当前 UI 测试仍通过替换用户 LittleFS 中的 `boot.py/main.py` 完成，
  不是 USB/esptool 协议级虚拟烧录；
- 设备中心 HTTP/WebSocket 实时串口、帧和输入执行器尚未接入；
- Tab5 的 ESP32-P4、MIPI-DSI、ST7121/ST7123 触摸与 C6 协处理器仍未完成；
- Core2 仍依赖 `-m 0`，PSRAM/cache 稳定性需继续处理；
- 音频、摄像头、射频、完整传感器和电气时序不在本轮范围。
