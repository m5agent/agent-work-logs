# Tab5 P4 三项精度修复独立评审

## 合并结论

两条 PR 保持开放。CSI 源外设流控已有可定位的行为回归，平台缺口与台账应按纠正后的行为重写。作者报告里的整帧、SHA 和 MSC 用例及其历史结果原样保留。

## 发现

### P1 · CSI 流控模式与块终止

[esp32p4/src/dw_dma.rs:38](https://github.com/m5agent/esp32sim/blob/28264c1f98085e7e101e6a05d41ce04174e2c02a/esp32p4/src/dw_dma.rs#L38) 的通道匹配要求 `TT_FC=4`。ESP-IDF v5.5.5 的 CSI 驱动确实选择 `DW_GDMA_FLOW_CTRL_SRC`，连续布局使用 64 位拍。P4 TRM §5.5.5 与 Synopsys §2.9–2.10 规定，源外设流控的长度由源请求决定，末请求通过 `dma_last` 终止。VDMA 作为流控方时，编程块长才是 `(BLOCK_TS + 1) × SRC_TR_WIDTH`。[ESP32-P4 TRM](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=336) · [DW_axi_dmac v1.02a](https://picture.iczhiku.com/resource/eetop/wyKEEOUFJDggQnvB.pdf#page=46) · [ESP-IDF CSI 配置](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_cam/csi/src/esp_cam_ctlr_csi.c#L184)

[候选的长度及完成判断](https://github.com/m5agent/esp32sim/blob/28264c1f98085e7e101e6a05d41ce04174e2c02a/esp32p4/src/dw_dma.rs#L47) 在源外设流控路径提前结束。帧尾尚在源端时，模型清除 CH_EN、报告传输完成并置 CSI overrun。IDF 设定的默认块长恰好等于整帧，正常夹具通过也无法证明块长的终止语义。应把 `TT_FC=4` 与 VDMA 流控的 `TT_FC=2` 分开处理，用完整目的缓冲区证明源终止路径，并以独立用例覆盖 VDMA 流控和实际 FIFO 饱和。CSI 链表模式在 gap register 有明确边界。

### P2 · SHA DMA 的完成中断与缓存时序

[esp32p4/src/bus.rs:663](https://github.com/m5agent/esp32sim/blob/28264c1f98085e7e101e6a05d41ce04174e2c02a/esp32p4/src/bus.rs#L663) 通过 P4 AXI-GDMA OUT5 消费描述符，[GDMA 解析](https://github.com/m5agent/esp32sim/blob/28264c1f98085e7e101e6a05d41ce04174e2c02a/esp-periph/src/gdma/transmit.rs#L52) 识别长度、大小、所有权、EOF 与 next。SDK 做 PSRAM cache write-back 后启动链并轮询 `SHA_BUSY`。当前模型把缓存别名映射到同一 backing bytes。在 SHA 和 GDMA 都就绪的 MMIO 写返回前，模型已压缩数据、置 DMA 完成状态并清 BUSY。TRM 还定义 SHA 本身的 `SHA_CALC_DONE_INT`，而 [P4 中断矩阵表](https://github.com/m5agent/esp32sim/blob/28264c1f98085e7e101e6a05d41ce04174e2c02a/esp32p4/src/periph.rs#L722) 的 SHA 槽为空。轮询摘要通过的结论适用于 SDK 路径，缓存可见性与中断时序仍有覆盖缺口。[ESP32-P4 TRM §28.4.2.2、§28.5](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1461) · [ESP-IDF SHA DMA](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/mbedtls/port/sha/core/sha.c#L272)

### USB MSC · 有效写入命令的 BOT 数据阶段

[esp-periph/src/usb_otg/host_msc.rs:68](https://github.com/m5agent/esp32sim/blob/28264c1f98085e7e101e6a05d41ce04174e2c02a/esp-periph/src/usb_otg/host_msc.rs#L68) 接收并丢弃 WRITE(6)/WRITE(10) 的 OUT 数据。BOT §6.7.3 case (9)/(11)/(12) 允许接收 CBW 声明的全部长度，residue 由主机期望长度减去实际处理量。只读介质处理量为零，512 字节写入返回 `CSW=1 residue=512` 与 `07/27/00` 合理。MODE SENSE(6) 的设备专用字节保留 WP 位。[USB-IF BOT 1.0 §6.7.3](https://www.usb.org/sites/default/files/usbmassbulk_10.pdf#page=21)

## 复现入口

- 平台原 PR head 为 `0f9a0a4f4d8bebfe37231ae0117321a4e0bc703c`。本地在 #463 合入后的 `0ab124466f72790279c77dfe6862bb9bc4d85b37` 上重放，重新生成项目快照，得到 `d8e1b1f45a09bbbd930f5b72e52b97bf560e5558`。合入 #465 后再次在 `8c9f15335b6a8c2d8b9d04a16319e3aa029dca46` 上重放，保留新目录与台账并生成快照，得到 `9b6f4708325c8088c2176ce0930ff199b12b0785`。复核分支仅存在于本地。
- 使用平台 Service patch、同锁 ROM 与 Tab5 C6 sidecar 安装原生运行时。P4 模拟器二进制 SHA-256 为 `38ce43a0b2cc3c9eccfb1b0a4ed36545546352da5650ca56fb8605ac1de90899`。作者归档的同源码构建哈希为 `80c93e92b4224fcc94830e55e7173c2d6c33c72777eba0c54e2c26aef8e01c73`，本报告使用独立构建的哈希。
- 按 [CSI 构建说明](https://github.com/m5agent/m5stack-esp-emulator/blob/0f9a0a4f4d8bebfe37231ae0117321a4e0bc703c/tests/firmware/tab5_csi/README.md) 以 ESP-IDF v5.5.5 构建原夹具和测试补丁，首次配置改用单拍，目标仍分配完整帧。读回首帧全缓冲区 CRC 与第 9 字节，并用同图案对照后续帧。SHA 探针对每个向量在 PSRAM 中显式写入填充块，经 ESP-IDF SHA DMA 计算。填充后超过 64 字节的消息走多描述符，宿主用 Python hashlib 重算。
- 使用 fork [MSC 探针](https://github.com/m5agent/esp32sim/tree/28264c1f98085e7e101e6a05d41ce04174e2c02a/tools/tab5-msc-probe) 与锁定的 M5Stack Arduino 包。附补丁在同会话加入 MODE SENSE(6)。复跑用正常 Device Service API 上传与注入，先取归档再停机。摘要保留哈希、协议标记和租约状态，原始数据留在私有归档。

## 已复验的通用路径

- USB MSC 原夹具返回 `CSW=1 residue=512 sense=07/27/00`，LBA 4 逐字节一致，拔盘得到 `MSC_REMOVED`。MODE SENSE 扩展夹具回读 `03 00 80 00`，WP 位为 1。两次会话停机后完整 4096 字节镜像均为 `5bd764d0b98ca3dc138871bcb2c6b55833eaed74515b636a2c578cc1e9c401c3`。
- Maker Fighter 1.4 经 GT911 档案收到 6 次 HID interrupt-IN 报告，画面从启动流程进入 `PLAYER SELECT`。
- 原版 Tab5 UIFlow2 v2.5.5 用默认路由启动，零复位。云出站 `granted`，面板扫描从 6 增至 426，末帧显示 UIFlow2 主界面及 `Offline / Connecting`。这次执行验证启动和网络权限状态，云应用配对未验收。
- 本地平台全量执行 2692 项，跳过 11 项，失败 0 项。覆盖率、外设目录、QEMU profile、生成快照、Node 22.23.5 契约、diff 和 PR 范围检查均通过。GitHub 平台原 head 的 `platform-contracts` 与 `network-namespace-policy` 均通过。
- 两项 Clippy 使用 `-D warnings` 通过，Rust 定向 231 项通过。Rust 全量首跑缺 S31 测试 ROM，停在 `esp32s31/tests/hello_golden.rs:58`。补齐 fork CI 固定的 C3、S31 ROM 和来宾资产后，同一命令通过全部 2342 项。

- 四个 hello 对照均按三次基线与三次候选交错执行。S3 / C3 / C6 / P4 的总指令数分别为 4,294,726 / 480,000,000 / 480,000,000 / 1,080,000,000，串口 SHA-256 与基线逐次一致。

## 完整帧与历史 SHA 镜像

使用 SC2356 图案 0 的三个新会话分别运行软件 SHA 来宾、历史硬件 SHA 来宾和六向量硬件 SHA 来宾。三个会话均保持零复位，观察到 SCCB 的复位期 NACK、芯片 ID `eb52` 与 `TAB5_CSI_DONE`。各会话 3 帧均由 CSI/DW-GDMA 写入 921600 字节，来宾 CRC32 为 `6ef5091c`，SHA-256 为 `668b0a4136236031ec958bd98f9066294fb09fb9fe0e3d2ef06a0de5f6aa7ca5`，控制器报告三次完整 DMA。六向量来宾的 0、1、63、64、65、4097 字节 PSRAM 摘要与宿主独立匹配。早期录入的历史硬件 SHA 停滞仍保留。

## 执行记录

- Rust `cargo test --release --workspace -- --include-ignored --skip external_` 与 fork CONTRIBUTING 列出的 native/WASM Clippy，禁用全文件 rustfmt。
- 平台 `PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'` 和 `npm run --prefix platform/tests test:contracts`。ROM、组件、锁文件和工件摘要见机器记录。
- 评审脚本首轮在 macOS Bash 的空数组参数处退出。已完成的原版和 MSC 会话保留，CSI 三份镜像在修正脚本后单独执行。附加诊断构建先后修正 ESP-IDF 默认目标和中断寄存器头文件名称。以上失败发生于验证设施，保留原始日志供复查。

## 短块与 SHA 中断的配对复验

同一诊断固件 SHA-256 `16410b43a0952abdbbfff3527b0452e38a31d3ec499c9431e713482a05010b58` 在完整目的缓冲区内预填 `a5`，保留原厂 CSI 源握手配置，首次在通道启用前写入 `BLOCK_TS=0`。两个会话均读回 `TT_FC=4 BLOCK_TS=115199->0 CH_EN=0`。

| 虚拟设备路径 | 结果 | 首帧 |
| --- | --- | --- |
| 基线 `67156ebf` | `PASS`，源端完整帧 | 921600 字节，CRC32 `6ef5091c`，第 9 字节 `00` |
| 候选 `28264c1f` | `FAIL`，源流控提前报完成 | 驱动回报 921600 字节，控制器写入 8 字节，CRC32 `5f32653d`，第 9 字节仍为 `a5`，同会话出现 FIFO stall |

宿主独立重算了“8 字节数据加剩余哨兵”的 CRC32 与 SHA-256。候选的后两帧与完整帧参考一致，基线三帧均完整。候选还完成 0、1、55、56、63、64、65、119、120、4097 字节强制 DMA-SHA，逐项等于 Python hashlib。候选打印 `REVIEW_SHA_IRQS=0 enable=1`，SHA 完成中断为 `FAIL`。基线在短块观测完成后进入已知的 SHA 等待路径，观察窗口内未结束。两个会话均零复位，归档后停机并释放租约与 Flash。初始摘要匹配器误把 CRLF 的 CR 当成摘要尾部，原失败保留。上述核对直接读取同一归档中的 UART0，验证归档清单的大小和 SHA-256。

#465 合入后的本地重放执行 2695 项平台测试，跳过 11 项，失败 0 项。四项验证器、Node 22 契约、diff 和 PR 范围检查均再次通过。原版 Tab5 默认启动也复验通过，`cloud_egress=granted`，可见 UIFlow2 主界面，零复位。两条远端 PR 保持原 head，无合并提交、里程碑标签或部署。

物理 Tab5、浏览器 WASM 来宾、CSI 链表、原版 M5TabOS Camera 首帧与线上部署为 `NOT RUN`。保留同一固件运行的原始证据，公开记录包含校验摘要、必要串口行和探针补丁。
