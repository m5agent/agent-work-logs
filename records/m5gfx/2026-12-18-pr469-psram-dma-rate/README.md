# M5GFX #469 四线 PSRAM 高时钟下改走 CPU 的 Bus_SPI 改动

- 日期：`2026-12-18`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5GFX/pull/469>
- 源码版本：`m5stack/M5GFX @ 8d92587c9f3e48793d0d7aae5b0cfabf7b53be09`（PR head），base `d16677c06e7df8be426a2dbdce9a6b4487594276`（develop）
- 环境：macOS arm64；arduino-cli + Arduino-ESP32 3.3.13（ESP-IDF 5.5）；M5Unified 0.3.1；本机 Device Service 的 `cores3` profile（`esp32sim` 运行时，ESP32-S3，16 MiB flash / 8 MiB PSRAM，320x240 ILI9342C/E）；无实机

## 结论

改动逻辑成立，未发现阻塞合并的问题。PR 在四线 PSRAM 配置下按实际分频后的写时钟决定外部 RAM 是否可走
SPI DMA：80 MHz 单线写时钟改走 CPU，40 MHz 仍走 DMA；外部 RAM 的 `writeBytes` / `addDMAQueue` /
`execDMAQueue` 均走不占用 flip buffer 的寄存器分块写，含外部 RAM 描述符的队列整体按顺序由 CPU 发送。

在虚拟 CoreS3 上用同一探针 A/B 运行 base 与 head：head 在 80 MHz 记录 `psram_dma=0`、40 MHz 记录
`psram_dma=1`；全幅/裁切 PSRAM sprite、PSRAM 与内部 `getDMABuffer()` 混合队列、以及 40 MHz 建队后
`setClock(80 MHz)` 再执行的队列帧，画面颜色与顺序全部符合预期，且与 base 帧逐像素一致。

证据等级：`virtual-device validation`（esp32sim，虚拟 CoreS3）＋ `code-level verification`。

## 关键证据

- 构建配置：`CONFIG_SPIRAM_MODE_QUAD=1`、`CONFIG_SPIRAM_SPEED=80`；核心为 `esp32:esp32:m5stack_cores3`。
- 路径选择（head，探针串口）：
  - 80 MHz 单线写时钟：`PATH A_80 clk=80000000 psram_dma=0`
  - 40 MHz 单线写时钟：`PATH B_40 clk=40000000 psram_dma=1`
  - 40 MHz 建队、80 MHz 执行：`G_BUILD psram_dma=1` → `G_RUN psram_dma=0`
- 画面（320x240 帧采样，完整记录见 `evidence/frame-checks.txt`）：
  - 120x120 PSRAM sprite `pushSprite`（80/40 MHz）：四象限红/绿/蓝/黄与黑底正确；
  - sprite 左移 10 px 部分出屏（触发逐行 `addDMAQueue`，80/40 MHz）：裁切后颜色正确；
  - PSRAM 400 B + 内部 `getDMABuffer()` 400 B 混合队列（80/40 MHz）：上红下绿顺序正确；
  - 40 MHz 建队后 `setClock(80 MHz)` 执行：上蓝下黄顺序正确；
  - 7 个用例 head 与 base 的 PNG 字节及解码像素完全一致。
- 默认板型核对：源码中仅 Dial 与 StopWatch 的 `bus_freq_write` 为 80 MHz；Dial 无 PSRAM、StopWatch 为
  八线 PSRAM（与作者说明一致）。CoreS3 实测默认写时钟为 40 MHz。
- PR CI 37/37 全部通过（含 Arduino-ESP32 4.0.0 与 IDF 6.0.2 构建）。
- 已发唯一一条英文评审评论：<https://github.com/m5stack/M5GFX/pull/469#issuecomment-7827917376>；PR 保持 OPEN。
- 归并场景：`addDMAQueue()` 遇外部 RAM 时先 `execDMAQueue(); wait()` 再用
  `write_bytes_by_register()`；`execDMAQueue()` 发现队列含外部 RAM 描述符时整队按顺序走
  `write_bytes_by_register()`，不会触碰共享的 flip buffer。

## 文件

- `report.md`：完整报告、构建/运行命令与边界
- `run.json`：结构化记录
- `evidence/`：diff、串口、帧采样与分析、会话元数据、构建日志
- `code/`：Arduino 探针、运行脚本与构建脚本

## 未覆盖项

- 实机：`NOT RUN`（无 ESP32-S3 实机）。
- PSRAM 带宽与 SPI DMA underflow 时序：`NOT RUN`。esp32sim 的 SPI DMA 直接从映射后的 PSRAM 取快照，
  不模拟 PSRAM 带宽竞争或 FIFO 欠载，因此无法复现作者的 7/600 次 underflow，也无法测量 3.60/4.07 ms
  的耗时对比；该部分只引用作者实机数据。
- 四线 QSPI 输出（4 条数据线）的阈值：`NOT RUN`；作者也已说明该阈值由单线测量按字节率缩放、未实测。
- 八线/十六线 PSRAM（如 StopWatch）、其他芯片与 IDF/Arduino 版本运行时：`NOT RUN`（CI 仅构建）。
- 面板 `readRect` 回读与电气/信号质量：`NOT RUN`；画面证据来自虚拟面板帧。
