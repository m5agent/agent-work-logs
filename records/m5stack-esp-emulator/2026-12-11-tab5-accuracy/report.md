# Tab5 三项运行时修复报告

## 根因与修复

- **P4-SHA-DMA**。ESP-IDF 把 SHA0 接到 AXI-GDMA OUT 触发器 5。原模型收到 `SHA_DMA_START` 后设置忙状态，P4 总线未处理 DMA 请求。修复从真实描述符链读取 SRAM 或 PSRAM，执行 START/CONTINUE，完成时清除 BUSY。短链置 OUT_DSCR_ERR，保持现有摘要。[固定 ESP-IDF 触发器表](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/soc/esp32p4/include/soc/gdma_channel.h)
- **DW-GDMA BLOCK_TS**。CSI 的官方 SDK 驱动写入连续块参数，P4 模型此前按整帧写。模拟器以 `(BLOCK_TS + 1) × 8` 作为该 64 位路径的写入上限。满块后 DMA 报告完成，剩余帧数据在桥接器置 overrun。启用 `IOC_BLKTFR` 时同时记录 block-done。通用外设流控有独立的握手与退出语义，本轮覆盖 CSI 帧级模型的缓冲区边界。[固定 ESP-IDF CSI 驱动](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_cam/csi/src/esp_cam_ctlr_csi.c) · [DesignWare DW-AXI-DMAC §5.2.3](https://www.scribd.com/document/962771796/DW-Axi-Dmac-Databook)
- **USB MSC 写保护**。旧模型在 WRITE CBW 就 STALL。新状态机接收数据阶段并丢弃字节，返回命令失败 CSW 和全部 residue。REQUEST SENSE 返回 DATA PROTECT `07/27/00`，原会话可以继续读盘。[USB-IF Bulk-Only Transport 1.0 §5.3、§6.7](https://www.usb.org/sites/default/files/usbmassbulk_10.pdf)

## 复现

- 运行时使用候选源提交、平台锁指定的 Service patch、P4 ROM 和 C6 sidecar。用 `scripts/bootstrap-esp32sim-runtime.py --with-tab5` 构建并校验，然后启动独立 Device Service 和状态目录。
- CSI 使用 ESP-IDF v5.5.5 `b774170ff46c393eeb5e495ea37936038d3f4f4f`、`esp_cam_sensor 2.0.1` 和 `esp_sccb_intf 0.0.9`。复用历史软件 SHA 和硬件 SHA 镜像，按 `tests/firmware/tab5_csi/README.md` 构建新增 PSRAM 向量的硬件 SHA 镜像。执行 `tests/firmware/tab5_csi/run_service.py`，新硬件 SHA 变体增加 `--sha-lengths`。保留 GPIO 复位 NACK、SCCB ID、DW-GDMA 完成和来宾 CRC/SHA。
- MSC 使用 `arduino-cli compile --jobs 4 -b m5stack:esp32:m5stack_tab5 --build-path "$PROBE_BUILD" "$RUNTIME_SOURCE/tools/tab5-msc-probe/msc_sector"` 和 M5Stack Arduino `3.3.10-a`。用 `tests/firmware/tab5_usb_msc/run_service.py --write-protect` 校对 DWC2 方向和长度、来宾 CSW/sense、LBA 4 写前写后数据和拔盘。停机后对上传的完整 4096 字节镜像重新计算 SHA-256。
- 两个用例都在同一会话先取证据 ZIP，再按 `purge=0` 停机。核对租约和可写 Flash 释放。公开摘要省略服务路径和原始日志。

## 来宾验收

| 路径 | 结论 | 观测 |
| --- | --- | --- |
| P4-SHA-DMA | PASS · virtual-device validation | 历史硬件 SHA 镜像 `8d555850409c547dbf00c0ff0e824d3407a2f58eb0bcf0bb41488316d70cce79` 到达 `TAB5_CSI_DONE`。新硬件 SHA 镜像 `6f29e70301048e582ed83794fa14e6aaf3a21964b2c2f274b02d9ff9c7e0871c` 比较 PSRAM 的 0、1、63、64、65、4097 字节，两个会话均匹配。 |
| CSI 连续块 | PASS · virtual-device validation | 原软件 SHA 镜像 `3720fe7d864464c157787ee3f0ea37147ab9e19aa5288db872afb42d1348093d` 与两份硬件 SHA 镜像共六个会话。每会话三帧各 921600 字节经 DW-GDMA 入 PSRAM，双图案 CRC32/SHA-256 匹配，复位计数为零。编程块小于帧时的哨兵与中断由 P4 总线单测确认。 |
| USB MSC 写保护 | PASS · virtual-device validation | 镜像 `a51d621e520f8dce4e3a4d0342048fa03140b7c61fe8d6e71c688b24fd853d4a` 验证 WRITE(10)、失败 CSW、REQUEST SENSE、再次读回 LBA 4 和拔盘。DWC2 记录 512 字节 OUT 和 18 字节 sense IN，完整介质 SHA-256 写前写后均为 `5bd764d0b98ca3dc138871bcb2c6b55833eaed74515b636a2c578cc1e9c401c3`。WRITE(6) 由单测覆盖。 |

运行时源提交 `28264c1f98085e7e101e6a05d41ce04174e2c02a`，P4 二进制 SHA-256
`80c93e92b4224fcc94830e55e7173c2d6c33c72777eba0c54e2c26aef8e01c73`。
历史 CSI 硬件 SHA 卡在 `sha_hal_wait_idle`，历史 MSC 在 CBW STALL 且没有 CSW。
这两次历史结果均保留在项目台账和缺口登记。[同会话证据](evidence/summary.json)

物理 Tab5、浏览器 WASM 来宾、原版 M5TabOS Camera 预览为 NOT RUN。CSI 驱动夹具使用连续块，未走 CSI 链表模式。

## 构建、契约与性能

- Fork `cargo test --release --workspace -- --include-ignored --skip external_` 通过 2342 项，失败 0 项。原生与 wasm32 Clippy 均以 `-D warnings` 通过。Cargo 报告一项现有的 wasm manifest 未用依赖警告。
- 平台 `PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'` 执行 2692 项，跳过 11 项，失败 0 项。覆盖率、外设目录、QEMU profile、项目快照四项验证器通过。Node 22.23.5 的 `npm run --prefix platform/tests test:contracts` 通过。
- 两个源码仓库均通过 `git diff --check`。平台 `check_pr_scope.py --base origin/main --head HEAD` 通过。
- 同编译器和 Service patch 的 esp32sim 基线 `67156ebf7c54f71d004cda109c0f76cfa68565bd` 与候选交替运行，每个固件每侧三次，各执行 3 秒来宾时间。四种固件的串口哈希和指令数逐次一致。CPU 用户态秒如下。[样本及输入哈希](evidence/hello-summary.json)

| 固件 | 指令数 | 基线中位数 | 候选中位数 |
| --- | ---: | ---: | ---: |
| hello | 4294726 | 0.0578 | 0.0582 |
| c3-hello | 480000000 | 0.3519 | 0.3503 |
| c6-hello | 480000000 | 0.2069 | 0.2079 |
| p4-hello | 1080000000 | 1.9707 | 1.9720 |

首次对照采集只取到末核计数。修正为汇总全部核心后重跑四个固件，表中使用重跑值，首轮采集保留在本地归档。

## 交付

- Fork 源提交 `28264c1f98085e7e101e6a05d41ce04174e2c02a`，平台提交 `0f9a0a4f4d8bebfe37231ae0117321a4e0bc703c`。
- 平台分支将 lock 指向 fork PR head 供复审。fork 合并时以实际合并提交重新锁定并核对运行时。
