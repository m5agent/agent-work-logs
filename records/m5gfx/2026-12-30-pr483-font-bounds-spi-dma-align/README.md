# M5GFX #483：字体表边界检查与 SPI DMA 描述符对齐修复

- 日期：`2026-12-30`
- 结果：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification` + `build`；实机与 AXI 8 字节路径运行时 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#483](https://github.com/m5stack/M5GFX/pull/483)
  「Fix font table bounds checks and align SPI DMA descriptors」，作者 `ainyan03`，英文，OPEN；
  处理前 comments / reviews 为 0 / 0
- 源码：PR head `f2ae0a088771ec07dc617ca1e7ae437d099059d4`
  （base `72a8bb701eb2dd8ac94e08557aa69ad43a6413be`；2 提交，2 文件，+15/-14）
- 环境：macOS arm64；ESP-IDF v6.1（esp32s3 / esp32p4 / esp32s31 preview）；
  Apple clang 21.0.0（host ASan）；Device Service `sticks3` profile（`esp32sim`，ST7789P3 135x240）

## 结论

两处修复均符合标题/正文声明，未发现阻塞合并的问题。

- **字体表边界**：`GLCDfont::drawChar()`、`FixedBMPfont::drawChar()` 先对无 `cp437` 且
  `c >= 176` 的字符做 `(c + 1) & 255` 回绕，再校验 `start..end`；`BDFfont::drawChar()` 在
  `std::lower_bound()` 返回 `end` 时直接走 dummy，不再解引用越界元素。
  - host ASan 对照：base 在 `Font0` 0xFF、自定义 `end=200` 字体、`AsciiFont8x16` 0xFF、
    `BDFfont` 超范围字符上均触发 `global-buffer-overflow`（`lgfx_fonts.cpp:223/309/390`，exit 134）；
    head 11/11 通过，0xFF 正确回绕到字形 0、自定义 `end` 边界返回 dummy，正常字符与 base 哈希一致。
  - 虚拟 StickS3（esp32sim）：head 全部检查通过、`PR483 SUMMARY fail=0`、最终帧为绿色条；
    base 在 `font0_ff`、`glcd_custom_end`、`ascii8x16_ff`、`fixed_custom_end` 4 项读到表外数据，
    画面哈希与预期不符，`normal_mix` 哈希（`bfd957ff`）与 head 一致。
- **SPI DMA 描述符对齐**：`_dma_queue`、`_dmadesc` 与两处 `_sct_desc` 改用
  `heap_caps_aligned_alloc(alignof(dma_desc_t), ...)`，释放仍走 `heap_caps_free()`。
  - ESP-IDF v6.1 中 `alignof(dma_descriptor_align8_t) == 8`，AXI SPI2 目标（P4/S31）下
    `LGFX_SPI_DMA_DESC_ALIGN8` 生效；S31 的内部 SRAM 未经 L1 cache，`MALLOC_CAP_DMA` 仅保证 4 字节
    对齐，head 显式 8 字节对齐符合 IDF 自身 SPI 驱动的 `DMA_DESC_MEM_ALIGN_SIZE=8` 做法。
  - head 在 esp32p4 与 esp32s31（preview）均构建通过，符号表引用 `heap_caps_aligned_alloc`；
    StickS3 虚拟设备上整屏与局部 DMA 填充均正常输出（S3 上 `alignof=4`，与 base 行为一致）。

证据等级：`virtual-device validation`（esp32sim StickS3）＋ `host-level test`（ASan A/B）＋
`code-level verification`（ESP-IDF 对齐实现与调用点）＋ `build`（esp32p4/esp32s31）。
`hardware validation`：`NOT RUN`。

## 关键证据

- PR 元数据、diff、CI：`evidence/pr483-metadata.json`、`evidence/pr483.diff`、
  `evidence/ci-summary.txt`（38/38 pass）
- 构建产物与 SHA256：`evidence/build-summary.txt`、`evidence/toolchain.txt`
- 目标编译与 AXI 对齐静态检查：`evidence/target-check.txt`
- ESP-IDF 对齐实现与 M5GFX 调用点整理：`evidence/idf-alignment-notes.txt`
- host ASan 对照：`evidence/host-summary.txt`、`evidence/host/head-full.txt`、`evidence/host/base-full.txt`
- 虚拟设备会话、串口与画面：`evidence/device/head/`、`evidence/device/base/`
- 实时设备 profile 检查：`evidence/device-profile.txt`

## 文件

- `report.md`：完整评审报告、代码位置、复现步骤与边界
- `run.json`：结构化记录
- `evidence/`：PR 元数据、diff、CI、构建、host 与虚拟设备日志/帧
- `code/`：host ASan 测试、ESP-IDF 固件探针、目标静态检查与脱敏设备运行脚本

## 未覆盖项

- `hardware validation`：`NOT RUN`；无实体设备，未测实机面板时序/波形。
- AXI 8 字节对齐缺陷的实际 `OUT_DSCR_ERR` 挂死：`NOT RUN`。实时设备列表中没有 ESP32-S31 profile；
  两个 ESP32-P4 profile（`corep4x`、`tab5`）使用 MIPI DSI 面板，且 P4 内部 SRAM 经 L1 cache，
  两者都不会触发该 4 字节对齐路径；仅做 esp32s31/esp32p4 构建与代码级核对。
- ESP-IDF 5.1.6 / Arduino 多版本矩阵由 PR CI 38/38 覆盖，本地只跑 ESP-IDF v6.1。
- 其他芯片上的 DMA 队列/SCT 路径未逐一运行时覆盖；StickS3 虚拟设备只覆盖 S3 的显示 DMA 填充。
- 非阻塞文档小项：`Bus_SPI.hpp:29` 仍写着 `MALLOC_CAP_DMA` 分配满足对齐，与本 PR 改为显式对齐分配后不一致。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/483#issuecomment-8209159092>（1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）
