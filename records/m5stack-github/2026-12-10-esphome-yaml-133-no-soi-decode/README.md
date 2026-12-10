# m5stack/esphome-yaml #133 — NO-SOI 定位：QVGA 取帧在首块数据即被丢弃

- 日期：`2026-12-10`
- 结果：`REVIEW`（源码级核对；hardware / virtual-device `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>，作者 `p0macs` 第四轮两条评论
  （<https://github.com/m5stack/esphome-yaml/issues/133#issuecomment-7582679185> 给出 INFO 级启动日志；
  <https://github.com/m5stack/esphome-yaml/issues/133#issuecomment-7582840670> 反馈官方最新示例仍失败、
  询问“我的设备有什么不同 / 能否刷你的预编译固件”）
- 源码版本：ESPHome `2026.11.2`（固定 `espressif/esp32-camera` `v2.1.7`，`esphome/idf_component.yml`）；
  ESP-IDF `v5.5.6`；M5 `UnitCamS3-UserDemo` `main`
- 环境：macOS 主机；本机 Device Service（`/api/v1/devices`）45 个 profile，仍无 `unit-cams3-5mp`
  （相机相关只有 `atoms3r-cam`、`timercamera`）；模拟器不建模 DVP 取帧

## 结论

1. 上一轮留下的二选一（`NO-SOI` vs 根本没有帧）已经由作者日志判定为 **`NO-SOI`**：
   传感器在出数据，但每帧的第一个 1 KB DMA 块里找不到 `FF D8 FF`，`cam_hal` 调
   `ll_cam_stop()` 丢弃该帧，帧队列始终为空，`esp_camera_fb_get()` 等满 4 s 超时返回 NULL，
   ESPHome 才打印 `Got invalid frame`。
   - `cam_hal.c:141-166` 的 `cam_verify_jpeg_soi()` 在 `cnt == 0` 时检查；
     非 PSRAM-DMA 路径检查的是已 memcpy 的 `frame_buffer_event->len`，即首块 1 KB（`cam_hal.c:346-362`）；
   - 日志中两次 `- 100 additional misses` 表示节流计数器到过 200，即约 200 帧连续被丢，
     不是偶发；
   - `W (26739) cam_hal: Failed to get frame: timeout` 与 `esp32_camera:254` 是同一件事的应用侧表现。
2. **这条日志同时证明 JPEG 帧缓冲覆盖没有生效**：`Allocating 15360 Byte frame buffer` 就是
   QVGA 的 `width*height/5` 自动值（`cam_hal.c:584-588`），`total_cnt: 15` 也是
   `15360/1024`（`cam_hal.c:464`）。上一轮建议的
   `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM=y` + `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE=76800`
   没有进入镜像。
   但 **它不是本次失败的原因**：SOI 检查发生在首块、容量检查之前，且日志中没有 `FB-OVF`。
3. 启动段其余各行均为正常状态，不是配置或接线错误：
   - `DMA Channel=0` / `cam init ok`：LCD_CAM DMA 已建立；
   - `PID=0x39e ... Detected MEGA_CCM` / `addr=0x1f`：SCCB 读通、传感器识别成功；
     `VER/MIDL/MIDH=0` 是因为该驱动只填 `PID`，不读 MID/VER；
   - `PSRAM DMA mode disabled`：`CONFIG_CAMERA_PSRAM_DMA` 默认 `n`（`Kconfig:233-239`），
     S3 上走内部 16 KB 环形 DMA + memcpy 到 PSRAM，属默认路径；
   - `buffer_size: 16384 / half 1024 / node 1024 / node_cnt 16`：JPEG 非 PSRAM-DMA 的固定常量
     （`target/esp32s3/ll_cam.c:546-549`），16 × 1 KB；
   - `mega_ccm: set_framesize` 后的 6 条 `Unsupported` 是 `set_dummy`/`set_gainceiling_dummy`
     对未实现控件的空实现（`mega_ccm.c:331-346`），不是帧尺寸被拒；尺寸被拒会打印
     `unsupported framesize` 并让 `esp_camera_init` 失败（`esp_camera.c:340-344`）；
   - 900 ms → 1912 ms 之间约 1 s 的空档是传感器 `reset()` 的 1 s 延时（`mega_ccm.c:55-64`）。
4. 因此故障只剩两类，日志无法再细分：
   (a) 采集从帧中间开始（VSYNC/首块时序、XCLK 或信号完整性）；
   (b) 传感器在 QVGA 下实际输出的不是 JPEG 封包（格式/寄存器路径），所以根本没有 SOI。
   区分手段按代价排序：修好并核对 `Allocating` 值 → 换成 M5 demo 已验证的 VGA/q16 →
   降 XCLK 到 10 MHz → 用 `pixel_format: RGB565` 绕开 JPEG 判据。
5. 作者“能否刷你的预编译固件”一问：作为对照实验有价值（可区分“我的构建/工具链”与“我的设备”），
   但目前证据更指向**单元/传感器批次差异**——同一份官方示例在 M5 的单元上正常、在作者单元上
   失败，而作者单元能正常跑 M5 自家 Easyloader 固件；且两边构建的 JPEG 缓冲都是 15360。

## 关键证据

- SOI 判定与丢帧路径：`evidence/esp32-camera-2.1.7-no-soi.txt`
  （`cam_hal.c:117-125,141-166,344-362`）。
- DMA 尺寸常量与 `total_cnt` 含义：`evidence/ll-cam-s3-jpeg-dma-sizes.txt`
  （`target/esp32s3/ll_cam.c:536-555`）与 `cam_hal.c:460-472`。
- 帧缓冲 AUTO/CUSTOM 选择：`evidence/kconfig-jpeg-frame-size.txt`（`Kconfig:233-266`）。
- 传感器驱动行为：`evidence/mega-ccm-framesize-stubs.txt`
  （`mega_ccm.c:55-64,91-107,139-147,306-346`）。
- M5 demo 的实际采集参数（VGA、q16、fb_count 2、无 reset pin、数据脚与示例一致）：
  `evidence/demo-hal-cam-config.txt`（`hal_cam.cpp:56-70`、`camera_pins.h`）。
- ESPHome 侧：`evidence/esphome-sdkconfig-write.txt`
  （`esp32/__init__.py:3617-3619,3826-3857`；`esp32_camera.cpp:250-256`；`esp_camera.c:338-344,360-362,387-394`）。
- 虚拟设备：`NOT RUN`；Device Service 45 个 profile 中无该机型，模拟器无 DVP 取帧模型。

## 文件

- `report.md`：逐行日志解读、判定链、未决点与下一步测试矩阵
- `run.json`：结构化记录
- `evidence/`：五份源码/配置摘录（含来源 URL 与抓取日期）

## 未覆盖项

- 未定位到底是 (a) 采集中途开始还是 (b) 非 JPEG 输出；需要作者按测试矩阵复测。
- `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE` 为何未生效未定论：ESPHome 2026.11.2 把用户
  `sdkconfig_options` 以 `RawSdkconfigValue` 原样写入 `sdkconfig.<name>`（`esp32/__init__.py:3617-3619,3826-3857`），
  机制上应当生效；需要作者提供构建目录内 `sdkconfig.<name>` 才能判定是“刷的不是这次镜像”
  还是“Kconfig choice 未被重新解析”。本轮不修任何仓库文件。
- 实机与虚拟设备均未运行；结论为源码级 + 作者自报日志对照。
- 5MP/1080p 路径未验证；本轮只讨论 QVGA。
