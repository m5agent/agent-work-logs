# #133 第七轮：工厂固件日志与发布资产核对

## 1. 输入

作者 `p0macs` 在 `2026-12-10T19:29:40Z` 回复（原文见 `evidence/author-comment-18.txt`），
按 @parker-int64 的要求补了主机环境说明、设备照片、购买时间（两年前 M5Stack 直购），
并给出四份 ESPHome Web 日志（reset 后抓取，因此首份日志缺 ROM banner 前的行）：

| 文件 | 场景 | 行数 | FB-OVF | NO-SOI |
| --- | --- | ---: | ---: | ---: |
| `ESP.Device-logs-factory-firmware.txt` | 覆盖在作者自定义固件上刷工厂，已配网 | 251 | 0 | 0 |
| `ESP.Device-logs-Easyloader-boot.txt` | 刷 Easyloader 后复位 | 67 | 0 | 0 |
| `ESP.Device-logs-factory-after-easyloader.txt` | 再刷工厂，**未复位** | 242 | **229** | 0 |
| `ESP.Device-logs-factory-after-easyloader-and-reset.txt` | 再刷工厂后按 “Reset device” | 220 | 0 | 0 |

工厂固件自报：ESPHome `2026.11.0`，编译于 `2026-12-10 18:57:33 +0800`，
`Reset Pin: 21`、`Resolution: 1920x1080 (FHD)`、`JPEG Quality: 63`、`Framebuffer Count: 2`、
PSRAM 8 MB、I2C 0x1F 在线。

## 2. 日志序列

1. **日志 1**：工厂镜像覆盖在作者当时失败的构建上。无 `cam_hal` 行，只有每 4 s 一条
   `Got invalid frame from camera!`。模组此前已处于“坏状态”，工厂初始化没能恢复它。
2. **日志 2**：Easyloader 自身是 ESP-IDF `v5.1.4`（编译于 2024-08-07）的应用，
   `factory` 4 MB + `spiffs` + `assetpool` 分区，自报 `camera init` 与
   `HAL injected, type UnitCamS3-5MP`；说明厂商镜像有自己的完整初始化，且与 ESPHome 无关。
3. **日志 3**：工厂镜像覆盖在 Easyloader 配好的模组上（芯片复位、模组 3V3 未断）。
   帧确实到达，但 `cam_hal: FB-OVF` 从 setup 起持续刷出（19:57:04–19:57:29 共 229 条），
   同时每 4 s 一条 `Got invalid frame`。说明 FHD 帧大于分配的 JPEG 缓冲。
4. **日志 4**：按 “Reset device” 后，`FB-OVF` 消失，只剩 `Got invalid frame`。
   模组回到坏状态（与上一轮一致），工厂镜像对此无诊断输出（见 §3.2）。

序列自洽：**好状态**（Easyloader 配置过）下工厂镜像能收到帧，但 FHD 溢出；
**坏状态**（芯片复位/断电后）下连帧都没有。前者是工厂资产的缓冲缺陷，后者是
ESPHome `mega_ccm` 冷启动缺口，两者叠加，所以工厂镜像在任何路径下都出不了图。

## 3. 代码/二进制核对

### 3.1 FHD 默认缓冲

`cam_hal.c` v2.1.7：

```
582  cam_obj->frame_cnt = config->fb_count;
583  cam_obj->width = resolution[frame_size].width;
584  cam_obj->height = resolution[frame_size].height;
586  if(cam_obj->jpeg_mode){
587  #ifdef CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_AUTO
588      cam_obj->recv_size = cam_obj->width * cam_obj->height / 5;
...
592  cam_obj->fb_size = cam_obj->recv_size;
```

1920×1080/5 = **414,720 B**。`fb_size` 是 `frame_buffer_event->len + pixels_per_dma`
的比较上限，超过即打印 `FB-OVF` 并 `ll_cam_stop()`（`:299-302`、`:377-380`）。
`FB-OVF` 用 `ESP_CAMERA_ETS_PRINTF`（`ets_printf`），不受 IDF 日志级别过滤，
因此日志 3 的 229 条是硬证据：帧 > 缓冲。

二进制里没有 76800 / 307200 / 414720 / 2073600 等常量（`evidence/factory-binary-strings.txt`），
与“使用 AUTO 计算”一致；但无法从 bin 读出 sdkconfig，414,720 仍标推断。
无论自定义值是多少，`FB-OVF` 已证明“该资产分配的缓冲 < 它收到的帧”。

### 3.2 工厂镜像没有 NO-SOI 诊断

`unit-cams3-5mp.factory.bin` 字符串统计：

- `NO-SOI`：0
- `Allocating`：0
- `FB-OVF`：2
- `DMA overflow` / `FB-SIZE` / `Giving up`：各 1

原因：NO-SOI 走 `CAM_WARN_THROTTLE`，整段被 `#if CONFIG_LOG_DEFAULT_LEVEL >= 2`
包住（`cam_hal.c:118-130`），`Allocating` 是 `ESP_LOGI`（`:501`）。
`CONFIG_LOG_DEFAULT_LEVEL` 来自 `esp32: framework: log_level`，默认 `ERROR`
（`esp32/__init__.py:2288` 的 `cv.Optional(CONF_LOG_LEVEL, default="ERROR")`，
`:3550` 写入 sdkconfig）；`logger: level: DEBUG` 只设置 ESPHome logger 的运行时级别，
不改变 IDF 编译期等级。作者自己的成功日志之所以有 NO-SOI，是因为他按建议加了
`esp32.framework.log_level: INFO`。

因此日志 4 的“没有 FB-OVF”只能说明那一 boot 没有溢出，不能说明是 NO-SOI 还是没帧。

### 3.3 附带观察：cam_apply 早于相机 setup

日志 1/4 在 `[C][component:164]: Setup esp32_camera took 1053ms` 之前出现
`[D][cam_ctl:272]: no sensor yet`，说明模板 select 的初始值触发 `cam_apply` 时
`esp_camera_sensor_get()` 仍为 NULL，设置被丢弃；同一次 dump 中 UI 初始
Vertical Flip 为 ON、相机状态为 OFF，也与此一致。这是工厂 YAML 的独立小缺陷，
不影响本轮缓冲结论，但会使用户在 UI 上看到的初始值并不等于 sensor 实际值。

## 4. 发布资产与仓库配置不一致

- 发布资产自报 FHD + 相机控制 UI + 麦克风 + `provisioning`/`improv_serial`/`improv_ble`；
- 仓库 `examples/camera/unit-cams3-5mp.yaml`（`main` 与 tag `2026.11.0` 相同）是 QVGA、
  无 UI、无麦克风、无 buffer override；
- 仓库树中没有 `unit-cams3-5mp.factory.yaml`，`.ci/firmware-targets.toml` 也没有该机型，
  因此无法从公开仓库确认资产用的是哪份 YAML、是否设置过 JPEG 帧缓冲。

这使“用工厂资产做对照实验”在修复前不成立：它测到的是资产自身的 FHD 缓冲缺陷。

## 5. 下一轮判别（已写入评论）

1. 工厂镜像启动后把 “Camera Resolution” 改到 `640x480`（选项存在，二进制含该字符串）。
   缓冲仍是 414,720 B，VGA 帧应能放下；若能出图，说明运行时重配可以恢复，作者得到一个可用路径。
   注意 `cam_apply` 在 boot 时早于相机 setup，必须在启动后从 HA 改，不能依赖初始值。
2. 维护者重编工厂资产：QVGA + `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE: 76800`（本项目实测可出图的配置），
   或保留 FHD + `≥ 2073600`（1 B/px，2 个 fb 共 4 MB，8 MB PSRAM 可承受）。
3. 纯 Python 环境对本次诊断已非必需；工厂镜像已把“作者构建 vs 作者硬件”分开。

## 6. 证据等级与限制

- 证据等级：作者硬件日志（四份附件）+ `code-level verification`（发布 bin 字符串、
  esp32-camera v2.1.7、ESPHome 2026.11.0/2026.11.2）。
- hardware `NOT RUN`：本机无 Unit CamS3-5MP。
- virtual-device `NOT RUN`：Device Service 45 个 profile 无该机型；模拟器不建模 DVP/PY260 取帧。
- 未测得 FHD JPEG 实际字节数、资产 sdkconfig；未验证运行时改 VGA 是否恢复；
  冷启动缺口仍未解。
