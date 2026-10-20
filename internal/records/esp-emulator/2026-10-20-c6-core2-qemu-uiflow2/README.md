# ESP-Emulator C6/Core2 虚拟主机适配

- 日期：`2026-10-20`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：内部多主控虚拟设备适配任务
- 源码版本：`esp-emulator @ 40b0f85`；QEMU `espressif/qemu @ da100c9`（S3/LX6）与独立 C6 QEMU 树 `febae18`
- 环境：macOS ARM64、QEMU 9.2.2、官方 UIFlow2 v2.5.3、QMP screendump/input-send-event

## 结论

Core2 已从“仅识别屏幕/触摸”推进到完整 `320x240` 首帧和 FT5x06
触摸重绘，状态为 `PASS`，测试暂用 `-m 0` 规避 PSRAM/cache 稳定性问题。

NanoC6 已通过 ESP32-C6 QEMU 的 USB-Serial-JTAG console 运行官方
UIFlow2 v2.5.3 和替换后的 `boot.py`/`main.py`，`M5.begin()` 返回板型
`140`；NanoC6 无显示屏，状态为 `PASS`（console 层级）。

Nesso N1 已完成 M5GFX 板型探测、ST7789 `135x240` 显示路径、QMP
触摸重绘，`M5.getBoard()` 返回 `23`；当前 screenshot 仍有行对齐伪影，
状态为 `PARTIAL`，不能把这次结果当作最终显示验收。

Core2/C6 改动后的 S3 回归已复跑 8 台，全部通过首帧+输入断言；
StopWatch 沿用前序记录，未在本轮新增重跑证据。

Tab5 仍为 `NOT RUN`：公开 UIFlow2 v2.5.3 在 ESP32-P4 bootloader 阶段
触发 `Load access fault`，且 MIPI-DSI/触摸/C6 协处理器模型未完成。

## 关键证据

- Core2：`PASS machine=m5core2 size=320x240 input=touch:160,183`；
  `evidence/core2-before.ppm`、`evidence/core2-after.ppm`。
- NanoC6：串口出现 `NANOC6_BOOT_FLAG`、`NANOC6_MAIN_START`、
  `NANOC6_BOARD 140` 和持续 `NANOC6_ALIVE`。
- Nesso N1：runner 返回 `PASS machine=esp32c6 size=135x240`，但图像
  存在行对齐伪影；保留 PPM/PNG 作为 PARTIAL 证据。
- patch：C6 补丁对 `febae18`、多机型补丁对 `da100c9` 均通过
  `git apply --check`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：串口日志与 screendump
- `patches/`：可复现的 C6 和 S3/Core2 QEMU 补丁副本
- `code/`：不适用；测试脚本保留在 `esp-emulator` 工作仓库

## 未覆盖项

- Nesso N1 像素流/行对齐伪影和真实屏幕色彩/亮度；
- Core2 PSRAM/cache 稳定性、真实触摸校准和完整外设；
- Tab5 的 ESP32-P4、MIPI-DSI、ST7123 触摸和 C6 协处理器；
- 设备中心 HTTP/WebSocket 实时预览接口；
- 任何真实硬件验收。
