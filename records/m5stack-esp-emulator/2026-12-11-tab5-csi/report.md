# Tab5 SC2356 CSI 取证

## 范围与改动

在 ESP32-P4 上实现一条 MIPI CSI 数字接收路径。Tab5 内部 I²C1
GPIO31/32 挂载 SC2356（0x36）。PI4IOE 0x43 P6 控制 CAM_RST，
相机按 SCCB 启停、几何和 Bayer 格式寄存器生成输入。CSI 接收器跟踪
复位、通道数与数据类型。Bridge FIFO 由 DW-GDMA 外设流控通道
读取，按固件配置写入 PSRAM，并通过原有中断矩阵交付完成事件。
数字 ISP 支持 RAW8 到 RGB565 的 Bayer 四像素块转换。

驱动和器件依据见 [P4 rev 1.3 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf)、
[ESP-IDF 5.5.5 CSI 驱动](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_cam/csi/src/esp_cam_ctlr_csi.c)
和 [SC202CS 2.0.1](https://github.com/espressif/esp-video-components/tree/52b416934c5ed92f2252e387609f586b1e20b256/esp_cam_sensor)。

## 功能取证

用 ESP-IDF v5.5.5 和 `esp-14.2.0_20260121` 构建
`tests/firmware/tab5_csi`，用 `pattern.py` 生成独立 Bayer 预期，
在锁定运行时的两个隔离 Device Service 会话分别执行 `run_service.py`。
CAM_RST 拉低时正地址 NACK，释放后读到 0xeb52。两个会话均完成三次
921,600 字节的 DW-GDMA 传输。两张图的 CRC32 分别为 `6ef5091c`
和 `7c9f530f`。对应的 SHA-256、调试行、原始证据包哈希和停机收据
见[摘要](evidence/tab5-csi-summary.json)。两次均无复位或 CSI FIFO stall。

首轮使用硬件 SHA 的夹具完成三帧 DMA 后卡在 `sha_hal_wait_idle`，
因此缺少摘要结果。后续夹具通过软件 SHA-256 读取相同类型的 DMA
缓冲区。设备服务执行先导出证据 ZIP，再以 `purge=0` 释放会话和 Flash 副本。

M5TabOS 0.9.2（M5Burner 2108694717575491586）通过来宾触摸进入
Camera。来宾读到 SC2356 PID 和 1600×1200 RGB565，界面停留在
“abrindo Camera...”。监控报告应用打开阶段卡住，控制器未产生首个
CSI DMA 完成。原版预览为 PARTIAL。来源为 [M5TabOS 0.9.2 源码](https://github.com/cparadaa/M5TabOS-sistema/tree/6863ad1a28e1abf7637194445c773fb79606e3f2)。

## 回归与维护

在 fork 执行 `cargo test --release --workspace -- --include-ignored --skip external_`，
native Clippy、WASM Clippy 和独立的 `external_tab5_csi_dw_gdma` golden。
平台使用 Python 3.13、Node 22，核对全量单元测试、Node contracts、目录与
覆盖 validators、快照、PR 范围和空白差异。结果见[执行记录](run.json)。

回滚从撤回平台 runtime lock 和 Tab5 相机准入开始。真机 DPHY、光学和
ISP 画质不在该结果覆盖范围内。
