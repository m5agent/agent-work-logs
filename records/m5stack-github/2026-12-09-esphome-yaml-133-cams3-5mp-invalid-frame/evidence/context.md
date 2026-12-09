# 上下文与外部引用

## issue 原文要点（m5stack/esphome-yaml#133，作者 p0macs，2026-12-09）

- 两种刷机方式都失败：M5Burner 预编译固件（<https://burner.m5stack.com/R7BZ3Z>，分享页
  描述为 ESPHome 320×240 JPEG 相机）与仓库 `examples/camera/unit-cams3-5mp.yaml` 自编译。
- 现象：始终 `Got invalid frame from camera!`。
- 日志（`[C]` 段）：PSRAM 8192 KB；`Name: PY260 camera`；`Internal: NO`；
  `Data Pins: D0:6 D1:15 D2:16 D3:7 D4:5 D5:10 D6:4 D7:13`；`VSYNC 42`、`HREF 18`、
  `PCLK 12`、`XCLK 11 @20MHz`、`I2C Pins: SDA:-1 SCL:-1`、`Reset 21`；
  `Resolution: 320x240 (QVGA)`；`Pixel Format: JPEG`；`JPEG Quality: 0`；
  `Framebuffer Count: 1`；`Framebuffer Location: PSRAM`；vflip/hmirror `ON`；
  其余 sensor status 全 0。
- 作者附带疑问：yaml 的 `jpeg_quality: 12` 似乎被忽略，启动报 0。

## 仓库示例（f59e284）

`examples/camera/unit-cams3-5mp.yaml`：`esp32.variant: esp32s3`、idl esp-idf、psram
octal 80MHz、i2c 17/41 + scan、LED GPIO14、`esp32_camera` 引脚与日志一致、
`resolution: 320X240`、`jpeg_quality: 12`。与 <https://docs.m5stack.com/en/homeassistant/cameras/unit_cams3_5mp>
文档一致，属于官方推荐配置。

## 上游历史

- **2.1.6 回归（已修复，非本次原因）**：`espressif/esp32-camera#846`
  "Regression: M5Stack CamS3 5MP does not work anymore"，由 `#828` 的 SCCB repeated-start
  改动引起；`#847` 恢复后 2026-06-05 发布 2.1.7。ESPHome `#16292` 记录 2026.4.0 起的同类
  报错，`#16293` 临时降级到 2.1.5，`#16846` 升回 2.1.7。2026.11 已含 2.1.7，故本次不是
  该回归。
- **同机型分辨率问题**：`m5stack/esphome-yaml#91`（2026-06-06，OPEN）——只有 320×240 稳定，
  640×480 起报同一错误；评论中 kevlare 给出可用 1920×1080 配置，并提到刷机后需断电数秒。
  与本文 `w*h/5` 缓冲上限的结论方向一致。
- **另一类故障（需用日志区分）**：`espressif/esp32-camera#769`（M5 5MP 收不到图 /
  framebuffer task 栈溢出）与 `#729`（`EV-EOF-OVF`）中出现
  `cam_hal: NO-SOI - JPEG start marker missing`，属数据通路/时序，不是 FB-OVF。

## 外部工程参考

- Prusa `Prusa-Firmware-ESP32-Cam`（@7c3c02c，2026-12-02）`ESP32_PrusaConnectCam/camera.cpp:152-156`：

  > MEGA_CCM sends bigger JPEG frames than the driver buffer for the frame size
  > (width * height / 5) and the photo is lost (cam_hal: FB-OVF). JPEG buffer 1 B per
  > pixel, the JPEG from the sensor has up to ~0.7 B per pixel. The M5Stack demo uses
  > buffer 2592 * 1944 for 5MP

  同一仓库 `doc/M5-Unit-CamS3/README.md` 给出 PY260 支持的分辨率（320×240、640×480、
  1280×720、1600×1200、1920×1080）与“只有 3 档 JPEG 质量”的说明。
- M5 官方 `UnitCamS3-UserDemo`（@5041024，分支 `unitcams3-5mp`）
  `platforms/unitcam_s3_5mp/components/esp32-camera/driver/cam_hal.c:376-377` 对 JPEG 固定
  `recv_size = 2592*1944`；`main/.../hal_camera.cpp:39-45` 的相机参数与 ESPHome 示例相同
  （20 MHz、JPEG、q12、fb_count 1、PSRAM、GRAB_WHEN_EMPTY）。
- `CamS3Library`（ginixsan）说明该模组存在新/旧硬件版本，并做 OV5640/OV3660/OV2640
  自动探测；与本次日志（识别为 PY260 且初始化成功）不冲突。

## 本机运行条件（为什么没有 runtime 证据）

见 `runtime-availability.txt`：Device Service 实时设备列表 45 个 profile 中没有
`unit-cams3-5mp`（仅有 `atoms3r-cam`、`timercamera` 两个相机类 profile，均非该机型）；硬件测试台只有 matrix / corep4 / sticks3 / stopwatch。模拟器不建模
DVP 取帧，无法产生或丢弃真实 JPEG 帧，因此 hardware / virtual-device 均为 NOT RUN。
