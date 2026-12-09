# 报告：m5stack/esphome-yaml #133 归因

## 1. 背景与现象

作者 p0macs 用两种方式刷了 Unit CamS3-5MP（SKU U174-B，ESP32-S3-WROOM-1-N16R8 + PY260
5 MP 相机）：

1. M5Burner 预编译固件 <https://burner.m5stack.com/R7BZ3Z>（该分享页描述为 ESPHome
   320×240 JPEG 相机固件）；
2. 仓库示例 `examples/camera/unit-cams3-5mp.yaml` 用 HA ESPHome Builder 自行编译。

两种方式都只得到 `Got invalid frame from camera!`。作者同时提出一个疑点：yaml 写
`jpeg_quality: 12`，启动日志却打印 `JPEG Quality: 0`。

贴出的日志为 `[C]` 配置段：PSRAM 8192 KB、相机引脚、QVGA、JPEG、fb_count 1、PSRAM、
各类 sensor status 全 0（vflip/hmirror 为 ON）。

## 2. 版本定位（确定日志来自哪个构建）

`esp32_camera` 的 `[C]` 行号可直接对应源码版本：

| 版本 | Camera 配置块 | Resolution | Pixel Format | JPEG Quality |
| --- | --- | --- | --- | --- |
| 2026.10.x | 124 | 139 | 140 | 153 |
| **2026.11.0 / .1 / .2** | **128** | **143** | **144** | **160** |
| 2026.12.0b2 | 123 | 138 | 139 | 156 |

issue 日志为 128 / 143 / 144 / 160，与 **2026.11.x** 逐行匹配。2026.11.2
`esphome/components/esp32_camera/__init__.py:457` 固定
`espressif/esp32-camera ref="2.1.7"`。因此作者自编译与（同一发布周期的）预编译固件都在
2.1.7 上。

## 3. 问题一：`JPEG Quality: 0` 是显示层现象

`esp32-camera v2.1.7` 的 `driver/esp_camera.c`：

```
360:  s_state->sensor.set_quality(&s_state->sensor, config->jpeg_quality);
361:  }
362:  s_state->sensor.init_status(&s_state->sensor);
```

`init_status()` 在 `set_quality()` **之后**执行；`sensors/mega_ccm.c:306-326` 的
`init_status()` 把 `status` 全部字段（含 `status.quality`）清零。ESPHome 2026.11 的
`dump_config()` 打印的是 `st.quality`（`esp32_camera.cpp:161,171`），于是恒为 0。
写寄存器本身发生在清零之前（`mega_ccm.c:172-180`，`IMAGE_QUALITY_REG`），所以 0 不代表
12 没生效。2026.12 beta 仍按同一方式取值（JPEG 模式下取 `st.quality`），行为相同。

结论：作者不需要追这条，也不是故障原因。

## 4. 问题二：`Got invalid frame from camera!` 的机制

ESPHome 2026.11 用独立 framebuffer task 持续 `esp_camera_fb_get()` 并把结果（含 NULL）
入队；`esp32_camera.cpp:254` 只在取到 NULL 时打印该警告。

NULL 来自 `driver/esp_camera.c:387,394`：`FB_GET_TIMEOUT` 为 4000 ms，`cam_take()` 超时
后在 `cam_hal.c:704` 打印 `Failed to get frame: timeout` 并返回 NULL。

帧为什么拿不到：`cam_hal.c:587-592` 默认（Kconfig `CAMERA_JPEG_MODE_FRAME_SIZE_AUTO`）
把 JPEG 帧缓冲设为

```
recv_size = width * height / 5      // 320×240 → 15,360 B
fb_size   = recv_size
```

非 PSRAM-DMA 路径下，一帧写满时 `cam_hal.c:296-302`：

```
if (cam_obj->fb_size < (frame_buffer_event->len + pixels_per_dma)) {
    ESP_CAMERA_ETS_PRINTF("cam_hal: FB-OVF");
    ll_cam_stop(cam_obj);
    continue;              // 该帧被丢弃，不进入 frame_buffer_queue
}
```

Python 传感器（PY260 / MEGA_CCM）的 JPEG 尺寸远大于 0.2 B/px：Prusa 固件注释给出
“最高约 0.7 B/px，M5 demo 用 2592*1944 缓冲”。320×240 时 15 KB 上限对应的正是 0.2 B/px，
普通室内画面在高质量档下会稳定超限，于是**每帧都 FB-OVF**，`fb_get()` 每 4 s 超时一次，
表现为“一直报 invalid frame”。

这与现场一致：相机初始化成功（能打印 sensor status，说明 SCCB 探测通过），但没有任何帧
交付。

## 5. 与可工作固件的差异（关键对照）

M5 官方 UnitCamS3 demo（`m5stack/UnitCamS3-UserDemo`，分支 `unitcams3-5mp`，@5041024）
在同一块板、同样参数下工作：

```
hal_camera.cpp:39-45   xclk 20 MHz, JPEG, VGA, jpeg_quality 12, fb_count 1,
                       fb_location PSRAM, grab_mode CAMERA_GRAB_WHEN_EMPTY
cam_hal.c:376-377      if (jpeg_mode) { recv_size = 2592*1944; fb_size = recv_size; }
```

即：相机参数与 ESPHome 示例完全相同，唯一实质差异是 **JPEG 帧缓冲 4.8 MB vs 15 KB**。
Prusa 的 ESP32-Cam 固件也为 MEGA_CCM 显式设置 1 B/px 缓冲，并在注释里写明“否则
cam_hal: FB-OVF，照片丢失”。

## 6. workaround

esp32-camera 2.1.7 提供 Kconfig 选项覆盖默认值（`Kconfig:241-266`）：

```yaml
esp32:
  variant: esp32s3
  framework:
    type: esp-idf
    sdkconfig_options:
      CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM: "y"
      CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE: "76800"   # 320*240*1 B/px
```

分辨率提高时按 `width * height` 放大（640×480 → 307200）。`jpeg_quality` 与分辨率无需改动。
2.1.8 起还有 `camera_config_t.jpeg_buffer_size`，但 ESPHome 未暴露该字段，且 2026.11 仍固定
2.1.7，所以 Kconfig 是当前唯一入口。

## 7. 上游历史与鉴别

- 2026.4–2026.5 的 `esp32-camera 2.1.6` 曾因 SCCB repeated-start 改动整体破坏 MEGA_CCM
  （esphome#16292 / espressif#846），2.1.7 修复；2026.11 已在修复版本上，所以本次不是那个
  回归。
- `m5stack/esphome-yaml#91`：同一机型只有 320×240 稳定，640×480 起报同一错误，与本文的
  缓冲上限结论一致（分辨率越高 `w*h/5` 越大，但仍低于 PY260 的 0.7 B/px）。
- espressif#769 / #729 是另一类：`NO-SOI - JPEG start marker missing`，属数据通路/时序，
  与 FB-OVF 可通过 `cam_hal` 日志区分。这也是回复中索取日志的原因。

## 8. 影响面与风险

- 影响范围仅 PY260（MEGA_CCM）等 JPEG 尺寸超出 `w*h/5` 的传感器在默认缓冲下的取帧；
  OV2640/OV3660 一般不受影响。
- workaround 增加每帧 PSRAM 占用（76,800 B/帧 × fb_count），8 MB PSRAM 下可接受；
  5 MP 全分辨率需要约 5 MB/帧，需按实际分辨率设置。
- 若作者日志实际是 `NO-SOI`，则本结论不适用，应转向 XCLK/DVP/reset 数据通路排查。

## 9. 未覆盖项

- 物理复现与 workaround 实测：`NOT RUN`（无该机型；测试台无此节点）。
- 虚拟设备：`NOT RUN`（Device Service 无 `unit-cams3-5mp` profile，模拟器无 DVP 取帧模型）。
- 编译验证 sdkconfig 生效：`NOT RUN`（本机无 ESPHome/ESP-IDF 构建环境）。
- 作者实际日志类别（FB-OVF / NO-SOI / NO-EOI）：未确认。
