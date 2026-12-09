# m5stack/esphome-yaml #133 — Unit CamS3-5MP `Got invalid frame from camera!` 归因

- 日期：`2026-12-09`
- 结果：`REVIEW`（仅 code-level verification；hardware / virtual-device `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>
- 源码版本：`m5stack/esphome-yaml @ f59e28455db1f877ba31910ddca2b9dc846db025`（示例
  `examples/camera/unit-cams3-5mp.yaml`）；`esphome/esphome @ 2026.11.2`
  （`esp32_camera`）；`espressif/esp32-camera @ v2.1.7 (202df95)`
- 对照来源：`m5stack/UnitCamS3-UserDemo @ 5041024`（分支 `unitcams3-5mp`，M5 官方可工作
  固件）；`prusa3d/Prusa-Firmware-ESP32-Cam @ 7c3c02c`
- 环境：macOS 主机；本机 Device Service（`/api/v1/devices` 实时列表无 `unit-cams3-5mp`
  profile）；硬件测试台当前节点为 matrix / corep4 / sticks3 / stopwatch，无该机型

## 结论

作者贴出的启动日志中 `esp32_camera` 行号（128 / 143 / 144 / 160）与 ESPHome **2026.11.x**
完全一致，该版本固定 `espressif/esp32-camera` **2.1.7**。`JPEG Quality: 0` 不是配置被忽略：
2.1.7 的 `esp_camera_init()` 先 `set_quality(jpeg_quality)` 再调用传感器 `init_status()`，
mega_ccm（PY260）的 `init_status()` 把整个 status 清零，而 2026.11 打印的正是
`sensor->status.quality`，所以 12 被写成 0 只是显示层现象。

`Got invalid frame from camera!` 只在 `esp_camera_fb_get()` 返回 NULL 时打印。2.1.7 默认把
JPEG 帧缓冲设为 `width * height / 5`（320×240 → 15,360 B），PY260 的 JPEG 约 0.7 B/px，
超限时 `cam_hal: FB-OVF` 丢弃整帧，`cam_take()` 4 s 超时返回 NULL，于是每约 4 s 打印一次该
警告。M5 官方 UnitCamS3 demo 对 JPEG 固定分配 `2592 * 1944`，Prusa 固件对 MEGA_CCM 用
1 B/px，均是在规避同一处默认值。已给出 `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM`
workaround，并请作者回传 `cam_hal`（`FB-OVF` / `NO-SOI` / `NO-EOI`）日志确认。

## 关键证据

- 版本定位：日志行号与 2026.11.x `esp32_camera.cpp` 的 128 / 143 / 144 / 160 一一对应；
  2026.10 为 124 / 139 / 140 / 153，2026.12 beta 为 123 / 138 / 139 / 156，均不匹配。
- 驱动版本：2026.11.2 `esp32_camera/__init__.py:457` → `esp32-camera` `ref="2.1.7"`。
- 告警来源：`esp32_camera.cpp:254`；NULL 来自 `esp_camera.c:387,394`
  （`FB_GET_TIMEOUT` 4000 ms）与 `cam_hal.c:704`（timeout）。
- 缓冲默认值：`cam_hal.c:587-588`（AUTO → `w*h/5`）；超限丢弃在 `cam_hal.c:296-302`。
- quality 显示为 0：`esp_camera.c:360` → `:362` → `mega_ccm.c:326`；打印在
  `esp32_camera.cpp:161,171`。
- 对照：官方 demo `cam_hal.c:376-377`（`2592*1944`）+ `hal_camera.cpp:39-45`
  （20 MHz、JPEG、q12、fb_count 1、PSRAM、GRAB_WHEN_EMPTY，与示例一致）；Prusa
  `camera.cpp:152-156`。
- 未运行验证：无该机型硬件；虚拟设备列表无对应 profile，且模拟器不建模 DVP 取帧，
  无法产生/丢弃真实 JPEG 帧。

## 文件

- `report.md`：完整分析、时序、workaround 与边界
- `run.json`：结构化记录
- `evidence/code-references.txt`：全部 file:line 摘录
- `evidence/context.md`：issue 原文要点、上游历史（2.1.6 回归、#91）与外部引用

## 未覆盖项

- 物理 Unit CamS3-5MP 复现与 workaround 实测：`NOT RUN`（无设备）。
- 虚拟设备复现：`NOT RUN`（无 `unit-cams3-5mp` profile；模拟器无相机 DVP 模型）。
- `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM` 在 ESPHome 构建中生效的编译验证：`NOT RUN`
  （本机无可用 ESPHome/ESP-IDF 构建环境）；结论来自 ESP-IDF 组件 Kconfig 机制与
  esp32-camera 自身 `CONFIG_OV5640_SUPPORT` 等同机制。
- 作者日志中实际是 `FB-OVF` 还是 `NO-SOI`：未确认，已在回复中索取 `cam_hal` 行。
- 高分辨率（640×480 以上）在加大缓冲后的可用性：`NOT RUN`。
