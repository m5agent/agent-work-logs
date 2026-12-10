# esphome-yaml #133 第四轮：INFO 级日志把丢帧原因锁定到 NO-SOI

## 1. 背景与现象

`m5stack/esphome-yaml#133`（Unit CamS3-5MP / PY260，ESPHome 报
`Got invalid frame from camera!`）在 2026-12-09、2026-12-10 已往返三轮：

1. 第一轮：从 ESPHome 行号定位到 2026.11.x + esp32-camera 2.1.7，提出“默认 JPEG 帧缓冲
   `width*height/5` 对 PY260 太小 → `FB-OVF`”的假设，并给出 sdkconfig 扩容 workaround；
2. 第二轮：作者反馈 `i2c_id` 下 `I2C Pins: SDA:-1 SCL:-1`，确认这是 `set_i2c_id()` 的设计行为；
3. 第三轮：作者找不到 GPIO43，确认其位于调试排针 P1（`TXD0`），并说明 UART0 在
   `USB_SERIAL_JTAG` 构建下会在二级引导阶段被摘下；上一轮据此要求把 `log_level` 提到 `INFO` 重编。

本轮作者给出两条新评论：

- **评论 7582679185**：INFO 级日志中出现
  `cam_hal: NO-SOI - JPEG start marker missing - 100 additional misses`（两次）、
  `Got invalid frame from camera!`、`Failed to get frame: timeout`，并贴出启动段
  `DMA Channel=0` … `Allocating 15360 Byte frame buffer` … `mega_ccm: set_framesize` + 6 条
  `Unsupported`；问“启动段这些行是什么”。
- **评论 7582840670**：按官方最新示例（`examples/camera/unit-cams3-5mp.yaml`）原样配置仍失败，
  问自己的设备有什么不同、能否刷 M5 的预编译固件。

作者环境（自报）：ESPHome 2026.11.2，ESP32-S3 rev0.2，8 MB octal PSRAM，4 MB flash 分区表，
`hardware_uart: USB_SERIAL_JTAG`，`log_level: INFO`，`resolution: 320X240`，`jpeg_quality: 12`，
`sdkconfig_options` 中含 `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM=y` 与
`CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE=76800`。

## 2. 结论与判定链

### 2.1 丢帧原因：NO-SOI，不是溢出

`esp32-camera` 2.1.7 中 JPEG 帧的接收状态机：

1. VSYNC → `cam_start_frame()`，`cnt=0`、`frame_buffer_event->len=0`；
2. 每个 DMA 块完成（`CAM_IN_SUC_EOF_EVENT`）先做容量检查，再在 `cnt == 0` 时做 SOI 检查；
3. 非 PSRAM-DMA 路径下，首块已 memcpy 的长度是 `dma_half_buffer_size` = 1024 B
   （`target/esp32s3/ll_cam.c:546-549`），SOI 检查范围就是这 1 KB；
4. `cam_verify_jpeg_soi()` 在范围内找不到 `FF D8 FF` 就返回 -1，
   `ll_cam_stop()` + `state = IDLE`，该帧不会入队（`cam_hal.c:346-362`）；
5. 帧队列空 → `cam_take(4000 ms)` 超时 → `esp_camera_fb_get()` 返回 NULL →
   ESPHome 打印 `Got invalid frame from camera!`（`esp_camera.c:387-394`、`esp32_camera.cpp:254`）。

作者日志的 `NO-SOI - ... - 100 additional misses` 由 `CAM_WARN_THROTTLE` 输出：第 1 次打印原句，
之后每 100 次打印一次摘要（`cam_hal.c:117-125`）。出现两次摘要即计数器到过 200 —— 连续约 200 帧
全部被同一判据丢弃，属确定性失败。

日志中**没有** `FB-OVF`，也**没有** `DMA overflow` / `Giving up GDMA reset`。这三个是无条件
`ets_printf`（不受 `CONFIG_LOG_DEFAULT_LEVEL` 影响），在 INFO 构建下必然可见。因此可排除：
帧缓冲溢出、PSRAM DMA 溢出、S3 GDMA 卡死。

### 2.2 帧缓冲覆盖没有进入镜像（但不是本次原因）

- `Allocating 15360 Byte frame buffer in PSRAM`：`15360 = 320*240/5`，即
  `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_AUTO` 分支（`cam_hal.c:584-588`）。
- `total_cnt: 15`：`frame_copy_cnt = recv_size / dma_half_buffer_size = 15360/1024`
  （`cam_hal.c:464`），与上一行互相印证。
- 其余三项 `buffer_size: 16384`、`half_buffer_size: 1024`、`node_cnt: 16` 是硬编码常量
  （`16 * 1024`，`target/esp32s3/ll_cam.c:546-549`），不随帧缓冲变化。

为什么没生效，本轮**未定论**：

- ESPHome 2026.11.2 把用户 `sdkconfig_options` 以 `RawSdkconfigValue` 原样写入
  `sdkconfig.<name>`（`esp32/__init__.py:3617-3619`），并在选项集变化时重写该文件
  （`esp32/__init__.py:3826-3857`）；`log_level: INFO` 同批生效，说明写 sdkconfig 的链路是通的。
- 因此只剩两种可能：运行的镜像不是这次重编的（作者也提到过 OTA 后会回退到旧固件，见 #91），
  或 `CAMERA_JPEG_MODE_FRAME_SIZE` 这个 choice 没有被重新解析。
- 判别方法：构建目录 `sdkconfig.<name>` 是否含
  `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM=y` 与 `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE=76800`；
  以及下次启动的 `Allocating` 是否为 76800。

即便覆盖生效，也**不会**改变本次失败：SOI 检查发生在首块、先于任何容量检查；首块被判 NO-SOI
的帧根本走不到溢出分支。

### 2.3 启动段逐行解读

| 日志 | 含义 | 是否异常 |
| --- | --- | --- |
| `s3 ll_cam: DMA Channel=0` / `cam_hal: cam init ok` | S3 LCD_CAM + GDMA 通道建立 | 正常 |
| `camera: PID=0x39e VER=0 MIDL=0 MIDH=0` / `Detected MEGA_CCM` / `addr=0x1f` | SCCB 读通，PY260 类传感器被 mega_ccm 驱动识别；该驱动只填 PID，不读 MID/VER，故其余为 0 | 正常 |
| `cam_hal: PSRAM DMA mode disabled` | `CONFIG_CAMERA_PSRAM_DMA` 默认 `n`（`Kconfig:233-239`）；DMA 写内部 16 KB 环，再 memcpy 到 PSRAM | 正常，默认路径 |
| `buffer_size: 16384, half_buffer_size: 1024, node_buffer_size: 1024, node_cnt: 16` | JPEG 非 PSRAM-DMA 的固定常量 16 × 1 KB | 正常 |
| `total_cnt: 15` | 帧缓冲 / 1 KB = 15360/1024 | 说明缓冲是 15360 |
| `Allocating 15360 Byte frame buffer in PSRAM` | QVGA AUTO = `w*h/5` | 覆盖未生效 |
| `mega_ccm: set_framesize` | QVGA 写入 `RESOLUTION_REG=0x01` 等 3 个寄存器 | 正常 |
| 6 × `mega_ccm: Unsupported` | `set_dummy` / `set_gainceiling_dummy`（`mega_ccm.c:331-346`）：曝光控制、AE level、增益控制、增益上限、彩条等未实现控件 | 无害 |
| `cam config ok` / `Setup esp32_camera took 1066ms` | 初始化完成；约 1 s 来自 `reset()` 的 `vTaskDelay(1000)`（`mega_ccm.c:55-64`） | 正常 |

若帧尺寸被拒，`set_framesize` 会返回 -1，`esp_camera_init` 会以
`ESP_ERR_CAMERA_FAILED_TO_SET_FRAME_SIZE` 失败（`esp_camera.c:340-344`），并在日志里出现
`unsupported framesize`；作者日志没有，且 `cam config ok`，说明 QVGA 被接受。

## 3. 剩余假设

日志只能把故障压到“首块 1 KB 不是 JPEG 帧头”，无法再区分：

- **H1 采集中途开始**：VSYNC 边沿/首块时序导致 DMA 从帧中间开始；XCLK 20 MHz 下信号完整性、
  排线/连接器裕量也可能落入这一类。
- **H2 非 JPEG 输出**：传感器在该分辨率下没有真正进入 JPEG 输出（格式寄存器/SCCB 写未生效），
  数据是 RAW/YUV，自然没有 SOI。

支持 H1 的旁证：作者单元能跑 M5 自家 demo（VGA、q16、fb_count 2、GRAB_LATEST、`reset=-1`，
数据脚与 ESPHome 示例完全一致），而同一份官方 ESPHome 示例在 M5 单元上正常、在作者单元上
稳定失败 —— 更像素器件的时序裕量/批次差异，而不是 YAML 差异。

支持 H2 的旁证：六条 `Unsupported` 说明 mega_ccm 驱动对该传感器的控制面覆盖很浅；不过
`set_pixformat` 只写一个寄存器，若它失败，M5 单元也应失败，故 H2 可能性低于 H1。

## 4. 给作者的测试矩阵（按代价排序）

1. **确认缓冲覆盖真的到达驱动**：检查 `sdkconfig.<name>`；下次启动 `Allocating` 应为 76800。
   若 sdkconfig 有而日志仍 15360，则问题在构建层，需换 build-level 方案。
2. **VGA + q16**：`resolution: 640X480`、`jpeg_quality: 16`，即 M5 demo 在作者单元上验证过的模式。
   VGA AUTO 缓冲为 61440；若出现 `FB-OVF` 说明帧确实更大，属于进展；若出图则锁定 QVGA 路径。
3. **XCLK 10 MHz**：NO-SOI 消失即 H1（时序/信号），建议保留 10 MHz。
4. **`pixel_format: RGB565`（QVGA）**：不需要 SOI；有帧即证明 8 位总线、PCLK、VSYNC/HREF 正常，
   故障在 JPEG 模式；仍无帧则指向采集起始/VSYNC。
5. 可选 A/B：去掉 `reset_pin: GPIO21`（demo 不驱动 reset）。检测已成功，预期影响小。

对“能否刷 M5 预编译固件”：可以作为“我的构建 vs 我的设备”的对照，但两边构建的 JPEG 缓冲同为
15360，示例 YAML 本身差异不足以解释；更有信息量的是上面的 2–4。

## 5. 环境与复现

本轮没有构建、烧录或运行任何固件：

- 主机：macOS，工作区 `/Users/m5agent/Documents/deepseek-harness/default-workspace`；
- Device Service：`GET http://127.0.0.1:8787/api/v1/devices` 返回 45 个 profile，
  相机相关仅 `atoms3r-cam`、`timercamera`，无 `unit-cams3-5mp`；
- 源码：按 tag 抓取 ESPHome `2026.11.2`、`espressif/esp32-camera` `v2.1.7`、
  `m5stack/UnitCamS3-UserDemo` `main` 的原始文件，摘录见 `evidence/`。

因此结果等级为 `REVIEW`：结论可复核，但没有运行验证。

## 6. 影响面与风险

- 不修改任何仓库文件；不改示例 YAML；不关闭 issue。
- 若后续确认 QVGA 路径在部分单元上失败，修复点可能在 `esp32-camera` 的 mega_ccm 驱动或
  M5 示例的默认分辨率/时钟，而不是用户配置。
- `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE` 未生效若确认为 ESPHome 侧问题，需要 build-level
  override，不应继续让用户改 YAML。

## 7. 未覆盖项

- 未判定 H1/H2；需要作者按第 4 节复测。
- 未解释缓冲覆盖为何未生效；需要 `sdkconfig.<name>` 与本轮镜像的构建时间。
- 未验证 640×480 / 1080p / 5MP 在该单元上的行为。
- 实机与虚拟设备均为 `NOT RUN`。
