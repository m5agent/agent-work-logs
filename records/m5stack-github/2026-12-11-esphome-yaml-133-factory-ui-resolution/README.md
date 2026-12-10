# m5stack/esphome-yaml #133 — 工厂固件 UI 多于示例、运行时改分辨率不恢复模组

- 日期：`2026-12-11`
- 结果：`REVIEW`（作者实机日志 + 发布资产二进制与源码级核对；hardware / virtual-device 均 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>，作者 `p0macs` 第八轮评论
  （`2026-12-10T21:00:54Z`：工厂固件 UI 功能远多于按 YAML 构建的固件，但只有 Active LED 可用；
  运行时把分辨率改到 640x480 / 320x240 仍 `invalid frame`；复位或断电后又回到 FHD）
- 源码/固件版本：ESPHome `2026.11.0` 发布资产 `unit-cams3-5mp.factory.bin`
  sha256 `f5301741fec09569c7578d9cf49cf6a5aa7e46dd4fcf99717c2f8f9fc89363bc`；
  `espressif/esp32-camera` `v2.1.7`；仓库 `m5stack/esphome-yaml` `main`
- 环境：macOS 主机只读核对；本机 Device Service `/api/v1/devices` 45 个 profile，
  无 `unit-cams3-5mp`（相机板只有 `AtomS3R-CAM`、`AtomS3R-M12`、`TimerCamera`）

## 结论

1. **`sensor status 10` / `6` 是 VGA / QVGA，不是错误码。** `cam_ctl` 打印的是驱动的
   `status.framesize`；在 esp32-camera v2.1.7 的 `framesize_t` 中 `FRAMESIZE_VGA` = 10、
   `FRAMESIZE_QVGA` = 6。工厂二进制里另有一条失败分支文案
   `PY260 rejected frame size %s`，本次日志没有出现，说明两次请求都没有落入该失败分支。
   因此可以排除“选择器传了非法或错误的分辨率枚举”这一可能。但要注意，
   `sensor->status.framesize = framesize` 是在写寄存器之前**无条件赋值**的
   （`mega_ccm.c:99`），且该 PID 没有 `get_reg`，所以这个值不能证明寄存器写入成功，
   也不能证明模组真的切换了输出模式——与此前 `vertical_flip` 设置无效的观察一致。
2. **运行时改分辨率不可能救回这次启动。** JPEG 帧缓冲在 `esp_camera_init` → `cam_config`
   → `cam_dma_config` 时按启动分辨率一次性计算并分配（`cam_hal.c:587-595`、`:480-501`），
   `set_framesize` 只重编程 sensor，不会重新分配缓冲。资产以 FHD 启动时 AUTO 缓冲约
   `1920*1080/5 = 414,720 B`，VGA 帧约 307 KB、QVGA 更小，都装得下；若真有帧到达，
   应该出图或至少出现 `FB-OVF`。作者贴出的这段日志没有 `FB-OVF`，只有持续
   `Got invalid frame`，说明这一启动里模组没有交出可识别的 JPEG。
3. **工厂镜像是一个未公开的、功能更全的构建，不是示例 YAML 的新版本。**
   `main` 分支没有该机型的 `*.factory.yaml`，`.ci/firmware-targets.toml` 没有对应
   `[[firmware]]` 条目，仓库里也没有 `cam_ctl` / `mic_ctl` 组件；而资产里有
   Camera Streaming、Microphone、Camera Resolution/White Balance/Special Effect、
   Vertical Flip/Horizontal Mirror、Brightness/Contrast/Saturation、JPEG Quality 等实体。
   发布页对该机型只给了 `.factory.bin`，没有 CI 其他目标都会带的 `.ota.bin` / `.elf`。
   所以作者按示例 YAML 构建出的功能少是预期差异，不是漏配。只有 Active LED 是唯一
   不依赖相机的执行器；其余都是相机/麦克风控制，没有帧时自然没有可观察效果。
4. **复位后回到 FHD 是资产的编译默认值。** 这正是上一轮 229 条 `FB-OVF` 对应的分辨率；
   当前是“FHD 默认溢出”与“冷启动模组不产 JPEG”两个独立问题叠加。
5. **处置建议不变，且应停止在分辨率上继续刷机。** 决定性缺口仍是冷启动初始化：Easyloader
   的驱动能从冷态把模组带起来，ESPHome + `mega_ccm` 只写部分寄存器。可交付的修法是
   固件侧补初始化序列，或示例不再重新初始化一个它无法重建的模组；资产侧应以实际出过图的
   默认值重编（QVGA + `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE: 76800`，或 VGA + 307200），
   并公开工厂 YAML 与 `cam_ctl`，否则该资产不可复现、不可审计。

## 关键证据

- 工厂资产 `cam_ctl` 字符串区（分辨率选项、`frame size %s -> sensor status %u`、
  `PY260 rejected frame size %s`）：`evidence/factory-cam-ctl-strings.txt`
- esp32-camera v2.1.7 `framesize_t` 枚举（VGA=10、QVGA=6）：`evidence/framesize-enum.txt`
- 帧缓冲一次性分配与 `FB-OVF` 判据：`evidence/cam-hal-frame-buffer.txt`
- 仓库无工厂配置/组件、发布资产只有 `.factory.bin`：`evidence/repo-targets-and-components.txt`、
  `evidence/release-assets.txt`、`evidence/example-yaml.txt`
- 作者第八轮原文：`evidence/author-comment-19.txt`
- Device Service 无该机型 profile：`evidence/device-service-camera-profiles.txt`

## 文件

- `report.md`：逐条分析、证据边界与可执行建议
- `run.json`：结构化记录
- `evidence/`：二进制字符串、枚举、驱动源码摘录、仓库与发布核对、作者原文

## 未覆盖项

- 无该机型实机：未测运行时改分辨率后模组是否真的换模式，也无法回读寄存器。
- 无法区分失败启动是“完全无帧”还是“NO-SOI 帧”：发布资产没有把 `NO-SOI` /
  `Allocating` 编进镜像（IDF 日志级别默认 ERROR）。
- 上一轮“第 3 项测试是否仍带 `reset_pin`”作者未答；不影响本轮结论。
- virtual-device `NOT RUN`：Device Service 无 `unit-cams3-5mp` profile，模拟器不建模
  DVP/PY260 取帧。
