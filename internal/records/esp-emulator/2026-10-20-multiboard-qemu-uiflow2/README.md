# ESP-Emulator 多主控 QEMU/UIFlow2 虚拟主机扩展

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：内部多主控虚拟设备适配任务
- 源码版本：`esp-emulator @ 40b0f85`；QEMU 基线 `espressif/qemu @ da100c9`
- 环境：macOS ARM64、QEMU `9.2.2`、官方 UIFlow2 `v2.5.3`

## 结论

9 台 ESP32-S3 虚拟主机已完成官方 UIFlow2 固件启动、首帧回传和输入重绘验收：
StopWatch、StickS3、AtomS3R、CoreS3、Cardputer-ADV、StamPLC、StackChan、
PaperColor、PaperMono。Core2 已进入 UIFlow2 `main.py`，M5GFX 识别
`320x240`、AXP192 和 FT5x06，但完整帧、触摸和 PSRAM/cache 稳定性仍是
`PARTIAL`。NanoC6、Nesso N1、Tab5 仍是 `NOT RUN`。

## 关键证据

- 构建或运行：多机型 QEMU patch 对声明的 QEMU base commit 通过 `git apply --check`。
- 产物或部署：补丁位于主工作仓库的 `patches/qemu-multi-board-uiflow2/`。
- 虚拟设备执行：9 台 S3 的 UIFlow2 测试均为 `PASS`；Core2 为 `PARTIAL`。
- 日志、测量或协议：QMP `screendump`、触摸/按键注入、串口启动标记和补丁检查。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：代表性设备截图和串口日志
- `patches/`：不适用；补丁留在主工作仓库
- `code/`：不适用；测试脚本留在主工作仓库

## 未覆盖项

- Core2 完整画面、触摸重绘和 PSRAM/cache 稳定性；
- NanoC6/Nesso N1 的 C6 后端板级/显示模型；
- Tab5 的 P4、MIPI-DSI、触摸和协处理器路径；
- 真实设备中心 HTTP 实时预览接口和真实硬件验收。
