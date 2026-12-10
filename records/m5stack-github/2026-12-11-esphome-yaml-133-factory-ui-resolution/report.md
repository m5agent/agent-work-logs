# esphome-yaml #133 第八轮：工厂固件 UI 差异与运行时分辨率变更

## 1. 背景

作者 `p0macs` 在 `2026-12-10T21:00:54Z` 补充了刷入发布资产
`unit-cams3-5mp.factory.bin`（ESPHome 2026.11.0）后的观察：

- 工厂固件的 UI 实体远多于按 `examples/camera/unit-cams3-5mp.yaml` 构建的固件；
- 但只有 Active LED 的开关有可观察效果；
- 在工厂 UI 里把分辨率改到 `640x480`、`320x240` 仍持续
  `[W][esp32_camera:254]: Got invalid frame from camera!`；
- 日志中出现 `[I][cam_ctl:296]: frame size 640x480 -> sensor status 10` 与
  `320x240 -> sensor status 6`；
- 设备复位或断电后，启动分辨率回到 FHD。

这是对上一轮“工厂资产默认 FHD 触发 FB-OVF”结论的直接跟进：上一轮建议作者
在运行时把分辨率降到 VGA/QVGA 以绕开 FHD 溢出，本轮作者执行了，但没有恢复出图。

## 2. 本轮新增证据与判读

### 2.1 `sensor status` 是 framesize 枚举值

发布资产中存在两条 `cam_ctl` 文案（`evidence/factory-cam-ctl-strings.txt`）：

```
PY260 rejected frame size %s
frame size %s -> sensor status %u
```

作者日志打印的 `%u` 为 10 和 6。esp32-camera v2.1.7 的 `framesize_t`
（`driver/include/sensor.h:94-123`）为：

| 值 | 枚举 | 分辨率 |
| --- | --- | --- |
| 6 | `FRAMESIZE_QVGA` | 320x240 |
| 10 | `FRAMESIZE_VGA` | 640x480 |

两次值与请求的分辨率一一对应；失败分支的专用文案 `PY260 rejected frame size`
没有出现。`cam_ctl` 源码不在 `m5stack/esphome-yaml` 仓库中，无法逐行确认它打印的
字段，但从“二进制文案 + 请求分辨率 + 枚举值完全对应 + 失败分支未触发”可以判断：
选择器传入的枚举正确、请求在支持范围内，`set_framesize` 没有走非法值回退。

**重要边界**：`mega_ccm.c:91-100` 在写任何寄存器之前就执行
`sensor->status.framesize = framesize;`，随后才 `write_reg()` 并返回 `ret`。
因此 `status 10/6` 不能证明寄存器写入成功，也不能证明模组真的切换到 VGA/QVGA；
它只能排除“UI 传了错误枚举”。该 PID 没有 `get_reg`（为 NULL），主机也无法回读，
这与之前 `vertical_flip` 设置无效的观察一致：不能假设驱动的写一定被模组接受。

### 2.2 运行时改分辨率不会重分配帧缓冲

`esp_camera_init()` 在初始化时调用 `cam_config()`；`cam_config()` 在
`cam_hal.c:580-596` 根据**启动时**的 `resolution[frame_size]` 计算 `recv_size`，
JPEG 模式且 AUTO 时为 `width * height / 5`，再令 `fb_size = recv_size`。
`cam_dma_config()`（`cam_hal.c:480-501`）在这一刻完成 PSRAM 帧缓冲分配。
之后 `set_framesize` 只是重编程 sensor，不会调用 `cam_config`，也不会重新分配。

因此：

- FHD 启动时 AUTO 缓冲约 `1920*1080/5 = 414,720 B`；
- VGA 帧约 307,200 B，QVGA 约 76,800 B，均小于该缓冲；
- 若模组在 VGA/QVGA 下真的交帧，应该出图；即使帧偏大，也应出现无条件
  `ets_printf` 的 `FB-OVF`（`cam_hal.c:298/376`）。

作者贴出的该段日志（`evidence/author-comment-19.txt`）只有连续的
`Got invalid frame` 与两条 `cam_ctl` 行，没有 `FB-OVF`。因此这一启动里没有
“帧到达但超缓冲”的证据，模组没有交出可识别的 JPEG。改分辨率既不是恢复手段，
也不能再作为缓冲区问题的判别手段。

### 2.3 工厂资产是另一套未公开的配置

对发布资产做字符串提取，可见完整的相机 UI 组件文案：

- `camera streaming` / `Camera Streaming`
- `Microphone`
- `Camera Resolution`，选项 `320x240`、`640x480`、`1280x720`、`1600x1200`、
  `2592x1944`、`1920x1080`
- `Camera White Balance`、`Camera Special Effect`（`SUNNY`/`OFFICE`/`CLOUDY`/
  `HOME`/`GRAYSCALE`/`SEPIA`/`NEGATIVE`/`GREEN`）
- `Camera Vertical Flip`、`Camera Horizontal Mirror`
- `Camera Brightness`、`Camera Contrast`、`Camera Saturation`、`Camera JPEG Quality`
- `Active LED`

而 `main` 分支：

- `examples/camera/unit-cams3-5mp.yaml` 只有 `Active LED` 与 `esp32_camera`；
- `.ci/firmware-targets.toml` 中没有该机型的 `[[firmware]]` 条目
  （只有 `.ci/compile-targets.toml` 的 `[[example]]`）；
- 没有该机型的 `*.factory.yaml`；
- 没有 `cam_ctl` / `mic_ctl` 组件（`components/` 列表与全仓 grep 均无）。

发布页 `2026.11.0` 的其他固件目标同时带 `.factory.bin`、`.ota.bin`、`.elf`，
该机型只有 `.factory.bin`。综合判断：该资产不是由仓库当前的示例/CI 目标产出的，
工厂配置与 `cam_ctl` 没有随仓库公开。这解释了“工厂固件功能多”：
它是另一套更完整的 demo 构建，而不是作者按示例 YAML 少配了实体。

“只有 Active LED 有效”同样是预期：相机类实体在无帧时没有可观察结果，麦克风开关
也没有视觉反馈；LED 是唯一不依赖相机的执行器。

### 2.4 复位后回到 FHD

工厂资产编译默认分辨率就是 FHD，每次启动按默认值初始化，这也正是上一轮日志 3 中
229 条 `FB-OVF` 的来源。当前失败是两件事叠加：

1. 资产默认 FHD 超出其 JPEG 缓冲；
2. 冷启动时 ESPHome + `mega_ccm` 无法把 PY260 初始化到能输出 JPEG 的状态
   （Easyloader 可以），断电/复位后丢失可用状态。

## 3. 处置建议

- 作者侧：不必再在分辨率上反复刷机；它既不能重建冷启动状态，也不再提供新信息。
  可保留当前工厂镜像用于观察，但真正可用的路径仍是“Easyloader 配置后的模组 + 能出图的
  构建”，且断电后不可持续。
- 维护者侧（@parker-int64）：
  1. 用实际出过图的默认值重编资产：`320X240` + `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE: 76800`
     （或 `640X480` + `307200`），避免默认 FHD 溢出；
  2. 公开工厂 YAML 与 `cam_ctl`，否则该资产不可复现、不可审计，默认值也无法在仓库内修；
  3. 长期解法在驱动侧：补 `mega_ccm` 的冷启动初始化序列，或让示例不再重新初始化
     一个它无法重建的模组。

## 4. 证据等级与未覆盖项

- 证据等级：**code-level verification**（发布资产 sha256 `f5301741…` 的字符串、
  esp32-camera v2.1.7 枚举与 `cam_hal.c`/`esp_camera.c`、仓库 `main` 目录与 CI 目标）
  加上作者的硬件日志。本文没有把作者日志当作我方实测。
- 我方 hardware：`NOT RUN`（测试台无 Unit CamS3-5MP）。
- 我方 virtual-device：`NOT RUN`（Device Service 45 个 profile 无该机型；模拟器不建模
  DVP/PY260 取帧）。按规则，host 侧源码核对不计为 virtual-device validation。
- 未区分失败启动是“完全无帧”还是“NO-SOI 帧”：资产未编入 `NO-SOI`/`Allocating`
  （IDF 日志级别默认 ERROR），本轮日志无法判定。
- `cam_ctl` 无公开源码，`sensor status` 字段是按二进制文案与枚举值推断，不是逐行确认。
- 上一轮“第 3 项测试是否仍带 `reset_pin`”仍未得到作者回答；不影响本轮结论。

## 5. 参考

- Issue：<https://github.com/m5stack/esphome-yaml/issues/133>
- 示例：<https://github.com/m5stack/esphome-yaml/blob/main/examples/camera/unit-cams3-5mp.yaml>
- 资产：<https://github.com/m5stack/esphome-yaml/releases/download/2026.11.0/unit-cams3-5mp.factory.bin>
- esp32-camera v2.1.7：
  <https://github.com/espressif/esp32-camera/blob/v2.1.7/driver/cam_hal.c>
  <https://github.com/espressif/esp32-camera/blob/v2.1.7/driver/esp_camera.c>
  <https://github.com/espressif/esp32-camera/blob/v2.1.7/driver/include/sensor.h>
