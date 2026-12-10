# 报告：Tab5 SC2356 / ESP32-P4 CSI 的独立评审与合并

## 背景与目标

分叉 PR [esp32sim#62](https://github.com/m5agent/esp32sim/pull/62) 新增 Tab5
SC2356 SCCB、CAM_RST 接线、ESP32-P4 CSI host/bridge、DW-GDMA 外设流控搬运和
最小数字 ISP；平台 PR [m5stack-esp-emulator#460](https://github.com/m5agent/m5stack-esp-emulator/pull/460)
为 Tab5 打开相机图像注入、把 `sc2356` 目录条目从 `planned` 提升为 `simulated`，
并登记设备本地用例与证据。

评审者没有参与实现。目标是确认模型语义与 ESP-IDF v5.5.5 `esp_cam_ctlr_csi` /
SC202CS 驱动一致、数据只经模拟 DMA 入来宾内存、平台契约完整，并在自有设备服务
实例上复跑后再合并。合并只做评审确认的必要修正：rebase 冲突、锁重钉、两处缺口
登记。

## 静态评审

### 运行时：寄存器与数据面

- CSI host/bridge 偏移对照 TRM 与 IDF：`CSI_HOST` 0x5009F000、`CSI_BRIDGE`
  0x5009F800（`esp32p4/src/csi.rs:11`），版本 0x00、lane 0x04、reset 0x08、
  PHY 0x40/0x44/0x48/0x4c，bridge 0x04/0x08/0x0c/0x10/0x14/0x18/0x1c..0x28
  与 `mipi_csi_host_struct.h` / `mipi_csi_bridge_struct.h` 一致；默认值
  （`dma_burst_len=128`、`afull=2040`、`type 0x18..0x2f`、`frame_cfg=0x011e01e0`、
  `dmablk=8191`、`host_ctrl=3`）逐项匹配。
- 时钟/复位门控：`0x500e6018` 的 bit10/11 是 CSI bridge/host sys clk，
  `0x500e60c0` 的 bit27/28 是 host/bridge reset，bit29 是 ISP reset
  （`esp32p4/src/periph.rs:870-875`），与 `hp_sys_clkrst_struct.h` 和
  `mipi_csi_ll.c` 的 claim 顺序一致。
- 数据类型过滤（`csi.rs:94`）使用 bridge `0x10` 的 min/max，IDF 的
  `mipi_csi_hal_init` 写 0x12/0x2f；RAW8=0x2a、RAW10=0x2b 在其内。行数检查
  只在 `vadr_num_check`（bit25）置位时生效，默认关闭，和驱动一致。
- DW-GDMA（`dw_dma.rs:34`）：`SAR=0x50104000`、`DAR` 64 位对齐、`CTL` 固定源/
  递增目标/64 位、`CFG_HI.TT_FC=4`（P2M、源外设流控）、`SRC_PER=1`，全部按
  `esp_cam_ctlr_csi.c` 的 contiguous 配置校验；完成位用 `DMA_TFR_DONE`(bit1)，
  通道使能位在完成后自清，`INTSTATUS`/`INTSIGNAL_ENABLE` 分立判定，与
  `dw_gdma_reg.h` 一致。数据经 `SdmmcMemory` 写入来宾 PSRAM，没有宿主侧伪造
  缓冲区；无通道时不写内存并把 `BUFFER_OVERRUN` 置位。
- 边界一：`capture` 不校验 `BLOCK_TS`。源流控下真实硬件按编程块长结束，模型按
  整帧长度写；若来宾编程的块长小于传感器帧，模型会多写。已验来宾（夹具
  115200×8B、M5TabOS 480000×8B）都精确匹配。归入缺口登记，不在本 PR 修。
- 边界二：`host_ready` 只接受单 lane（`csi.rs:88`）。Tab5 SC2356 是 1-lane，
  两 lane 配置会被当作 discard；文档已写明 one-lane。
- 传感器（`esp-soc/src/devices/sc2356.rs:91`）：0x36 地址、0x3107/8 ID
  `0xeb52`、0x0100 sleep、0x3031 bit depth、0x3208..0x320b 几何、0x3221
  mirror(0x06)/flip(0x60) 与 SC202CS 驱动 `sc202cs.c` 的读写一致；软复位写
  0x0103 bit0 清表。CAM_RST 经 PI4IOE 0x43 P6（`esp32p4/src/tab5.rs:39`）：
  拉低时 `start()` 返回 false → NACK，释放后才能读写，实证见复跑。
- ISP（`esp32p4/src/isp.rs:39`）：`CNTL` 0x08（MIPI_DATA_EN bit0、ISP_EN
  bit1、DEMOSAIC bit6、out_type 31:29=4 为 RGB565）、`FRAME_CFG` 0x10
  （vadr/hadr/bayer 28:27）与 `isp_reg.h`、`isp_ll_set_*_color_format` 一致；
  只做 2×2 Bayer 复制的数字转换，未建模统计/画质/中断，文档已声明。

### 平台

- 注入：`camera_image_artifact_id` 只接受 SHA-256
  （`platform/tools/device_service.py:15415`）、≤8 MiB（`:15422`）、
  `use_esp32sim` 且设备在 `CAMERA_DEVICES`（`device_service_esp32sim.py:146`）
  内，按会话记录到 `source_artifacts`；CLI 侧 `--cam-image` 接受 P6 PPM/BMP
  （`esp-soc/src/picture.rs:137`），JPEG 走 `set_camera_jpeg` 默认拒绝。
- 目录：`sc2356` 为 `simulated`，`data_plane`、`injection`、
  `tested_devices=[tab5]`、`address=0x36`、bus `mipi-csi-1l-sccb`；
  `runtime-coverage.json` 新增 `tab5-csi-sc2356` 用例与 `case_models`，
  Tab5 外部用例从 7 增至 9（本轮另并入 #457 的 USB MSC）。validators 通过。
- 证据夹具：`tests/firmware/tab5_csi` 用 ESP-IDF v5.5.5 + `esp_cam_ctlr`
  原驱动、独立 `pattern.py` 预算 Bayer 字节，`run_service.py` 校验固件导入
  哈希、运行时身份、`reset_count=0`、逐帧 CRC/SHA、证据 ZIP 成员哈希、
  `[csi]` 完成行无 FIFO stall，并先导出 ZIP 再 `purge=0`。
- 断言边界：`pattern.py` 与被测模型使用同一 Bayer 相位约定
  （`2-(y&1)-(x&1)`），因此 CRC 一致证明 DMA 字节通路，不独立证明颜色相位；
  ISP 画质不在范围内。

## 关键判断

### `sha_hal_wait_idle` 卡住：是 P4 SHA DMA 模型缺口，不是 CSI 缺陷

首轮夹具（镜像 `8d555850…`）三帧 DW-GDMA 完成后卡在 `sha_hal_wait_idle`。
来宾经 mbedtls 硬件 SHA 对 PSRAM 缓冲做摘要：写 `SHA_DMA_START`（0x1c）后轮询
`SHA_BUSY`（0x18）。`esp-periph/src/sha.rs` 在 DMA_START/CONTINUE 置
`busy`/`dma_pending`，但只有 ESP32-S3、C3、C6 的总线调用 `dma_step`
（`esp32c3/src/bus.rs:206`、`esp32c6/src/bus.rs:318`、`esp32s3/src/bus/dma.rs:970`）；
`esp32p4/src` 没有任何 SHA DMA 服务，`busy` 永不回落。已补缺口登记与 backlog
项（`P4-SHA-DMA`），本 PR 不修。

### M5TabOS 0.9.2 Camera 卡点：在 esp_video 启流段，不是 SCCB

公开源码（`cparadaa/M5TabOS-sistema@6863ad1a`，`main/hal/tab5_camera.cpp`）
显示 Camera 走 esp_video 2.0.1 的 `/dev/video0` V4L2 路径：`esp_video_init`
→ `S_FMT(RGB565)` → `REQBUFS/QBUF` → `STREAMON`。`csi_video_start`
（esp_video 2.0.1 `src/device/esp_video_csi_device.c`）的启流顺序是
CSI 控制器启动 → `esp_video_isp_start_by_csi` → 传感器 `S_STREAM`。来宾串口最后
一条应用日志是 `S_FMT` 返回后的 `capturando: 1600x1200, fourcc 0x50424752`，
之后 SCCB 没有 `0x0100=1`，因此卡点在这三段内；SCCB 初始化表与传感器探测均已
完成。原证据的串口按应用标签过滤，不能区分“返回错误并打印”与“永久等待”。
模型侧 P4 ISP 只有 `CNTL`/`FRAME_CFG` 与 `0x64/0x68/0x70` 读值，
`0x500a1 "ISP" => []` 无中断源、无 AE/AWB 统计，ISP 流水线的启动与统计路径无法
按原版完成。已把范围与下一步（esp_video 2.0.1 夹具定位首个失败调用）写入缺口
登记与 `TAB5-01-ISP` backlog 项；不在此 PR 修。

## 本轮修正

1. `docs/runtime-model-gap-register.md`：新增 P4 SHA DMA 缺口；把原版 Camera 的
   阻塞范围收紧到 esp_video 启流段并说明模型缺口。
2. `docs/project-backlog.md`：新增 `P4-SHA-DMA` 与 `TAB5-01-ISP` 两项。
3. `docs/validation-ledger.md`：在硬件 SHA 失败处指向缺口；新增合并运行时的
   复审复跑条目。
4. rebase 冲突：`cli/src/lib.rs` 保留 #63 的 `service_stereo: Option<usize>` 端口
   选择并继续允许 P4 `--cam-image`；平台侧合并 #457/#459 的用例、目录与文档条目，
   重算 `inventory_api.source.json` 的契约哈希。
5. 重钉 `scripts/esp32sim-runtime.lock.json` 到 #62 合并提交 `505246cf`，并在证据
   摘要追加 `review_replay`（合并运行时、两张图、默认 UIFlow2 会话）。

## 复跑证据（自有设备服务实例，端口 19184）

- 运行时：合并提交 `505246cfd0cc42090f537bedc526004b29769efb`
  （tag `m5-milestone-tab5-csi-20261211`，树与受审 `cd7478ce` 相同），P4 二进制
  SHA-256 `9b6ad2c4ea4cc0d68f375af93ed93e6d1ccf8d718311b55a3159bfc7fa038927`。
- 固件：按平台夹具用 IDF v5.5.5 `b774170f` + `esp-14.2.0_20260121` 重建，合并
  镜像 `3720fe7d864464c157787ee3f0ea37147ab9e19aa5288db872afb42d1348093d`
  （与实现者构建逐字节相同）。
- 两张 PPM 各三帧 921,600 字节：CRC32 `6ef5091c` / `7c9f530f`，逐帧 SHA-256
  `668b0a41…` / `38d19b3b…` 与 `pattern.py` 预期一致；`[csi]` 每次三行
  `dw-gdma=complete`，无 FIFO stall；两会话 `reset_count=0`，导出 ZIP 后
  `purge=0` 释放租约与虚拟 Flash。ZIP SHA-256 `8d3572d1…` / `1103e8eb…`。
- Tab5 默认 UIFlow2（原版 `979fb10c…`）：启动到在线主页，`reset_count=0`，
  云授权 `granted`，会话 `89b7d40c33b74f1ab3c2224e12e28c39`，截图
  SHA-256 `449ef0a9…`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 合并镜像与实现者逐字节相同（重放构建） |
| device_response | PASS | SCCB reset NACK、ID `0xeb52`、三帧 DMA 完成 |
| data_behavior | PASS | 两图 CRC32/SHA-256 逐帧匹配，无 FIFO stall |
| visual_or_physical | PARTIAL | 默认 UIFlow2 主页截图；M5TabOS Camera 首帧未完成 |
| review | PASS | 寄存器/数据面逐项对照 TRM 与 IDF 驱动 |
| delivery | PASS | #62 合并 `505246cf` + tag；#460 合并 `f8419d1c` |

## 验证边界

- 物理 Tab5、真实 MIPI D-PHY、光学、ISP 画质与 JPEG：`NOT RUN`。
- M5TabOS Camera 首帧：`PARTIAL`（阻塞范围已定位到 esp_video 启流段）。
- P4 SHA DMA 硬件摘要：`NOT RUN`（模型缺口）。
- 浏览器 WASM 未涉及本路径。

## 回滚

撤回平台 `scripts/esp32sim-runtime.lock.json` 到 `10f35f29`（#63 合并）并移除
`tab5-csi-sc2356` 用例、`CAMERA_DEVICES` 的 `tab5` 与 `sc2356` 的 `simulated`
状态；运行时侧可直接以 `10f35f29` 重建。
