# M5GFX #483 评审报告

## 问题来源与目标

外部 PR [m5stack/M5GFX#483](https://github.com/m5stack/M5GFX/pull/483)（作者 `ainyan03`，英文，
OPEN，处理前 0 评论/0 评审）包含两个提交，目标是修两处独立缺陷：

1. `a45670aa`（作者 `ItsLimitlezz`）：`GLCDfont::drawChar()`、`FixedBMPfont::drawChar()` 在无
   `cp437` 时把 `>= 176` 的字符加 1，`0xFF` 会变成 256 读越界；且原实现在加 1 前检查范围，
   自定义字体 `end` 处的字符加 1 后同样越界。`BDFfont::drawChar()` 在字符大于所有索引项时
   解引用 `std::lower_bound()` 返回的 `end`。
2. `f2ae0a08`（作者 `richcj10`）：P4/S31 等 AXI-DMA 芯片 `dma_desc_t` 为 8 字节对齐
   （`dma_descriptor_align8_t`，16 字节），而 `MALLOC_CAP_DMA` 并不总是 8 字节对齐；描述符地址
   `% 8 == 4` 时 AXI-DMA 报 `OUT_DSCR_ERR`，`writeBytes()` 卡死。将所有描述符/队列分配改为
   `heap_caps_aligned_alloc(alignof(dma_desc_t), ...)`。

base：`72a8bb701eb2dd8ac94e08557aa69ad43a6413be`（develop）；head：
`f2ae0a088771ec07dc617ca1e7ae437d099059d4`；diff 2 文件 +15/-14。

## 结论

两处修复都正确，与描述一致，未发现阻塞合并的问题。

- 字体侧：host ASan 对照验证 base 的三类越界读取在 head 全部消失；虚拟 StickS3 上 head 全部
  检查通过，base 的 0xFF / 自定义 `end` 边界 4 项输出错误（读取表外数据），正常路径哈希一致。
- DMA 侧：四个分配点都改为显式对齐，释放函数无需改动；ESP-IDF v6.1 源码确认 S31 内部 SRAM
  不经 L1 cache 时 `MALLOC_CAP_DMA` 仅 4 字节对齐，head 显式 8 字节对齐与 IDF 自身 SPI 驱动
  （`DMA_DESC_MEM_ALIGN_SIZE=8`）一致；esp32p4 与 esp32s31（preview）构建通过。
- 非阻塞文档小项：`Bus_SPI.hpp:28-29` 注释仍称 `MALLOC_CAP_DMA` 分配满足描述符对齐，与本 PR
  改成显式对齐分配后的实现不一致，建议顺手更新。

证据等级：`virtual-device validation`（esp32sim StickS3，135x240 ST7789P3）＋
`host-level test`（Apple clang ASan A/B）＋ `code-level verification`（ESP-IDF 对齐实现核对）
＋ `build`（esp32p4 / esp32s31 preview）。`hardware validation`：`NOT RUN`。

## 代码位置核对

- `src/lgfx/v1/lgfx_fonts.cpp:166-177`：`GLCDfont::drawChar()` 先 `if (!cp437 && c >= 176 &&
  c <= end) c = (c + 1) & 255;`，再做 `start..end` 校验后 `drawCharDummy()`。
- `src/lgfx/v1/lgfx_fonts.cpp:354-366`：`FixedBMPfont::drawChar()` 同样的回绕与事后校验。
- `src/lgfx/v1/lgfx_fonts.cpp:383-392`：`BDFfont::drawChar()` 引入 `end` 指针，`it == end || *it != c`
  时走 dummy。
- `src/lgfx/v1/platforms/esp32/Bus_SPI.inl:1340,1742,1862,1907`：`_dma_queue`、`_dmadesc`、两处
  `_sct_desc` 使用 `heap_caps_aligned_alloc(alignof(dma_desc_t), ...)`。
- 释放点 `Bus_SPI.inl:1345,1740,1860,1861,1905,1906` 保持 `heap_free()` / `heap_caps_free()`；
  `heap_free()` 在 `platforms/esp32/common.hpp:186` 即 `heap_caps_free()`，IDF 的
  `heap_caps_aligned_alloc` 文档与实现均用 `heap_caps_free()` 释放。
- `Bus_SPI.hpp:28-31,105-109`：`LGFX_SPI_DMA_DESC_ALIGN8` 条件下 `dma_desc_t = dma_descriptor_align8_t`。
- ESP-IDF v6.1：`components/esp_hw_support/heap_align_hw.c:54-76` 将请求对齐提升到
  `max(cache line, requested alignment)`；`components/hal/cache_hal.c:315-329` 在未定义
  `SOC_CACHE_INTERNAL_MEM_VIA_L1CACHE` 时对内部 SRAM 返回 0（S31），P4 定义了该宏
  （`soc/esp32p4/include/soc/soc_caps.h:189`）；`components/esp_hal_dma/include/hal/dma_types.h:38-54`
  中 `dma_descriptor_align8_t` 为 aligned(8)/16 字节。`esp_driver_spi/src/gpspi/spi_common.c:369-370`
  自身用 `heap_caps_aligned_calloc(DMA_DESC_MEM_ALIGN_SIZE, ...)`（AXI 时为 8）分配描述符。

## 执行环境与命令

### Host ASan 对照（字体）

- 编译器：Apple clang 21.0.0 arm64；`-std=c++14 -g -O1 -fsanitize=address -fno-omit-frame-pointer`；
  无窗口 SDL 计时桩。
- 构建：`code/host/build_host.sh <M5GFX base 或 head 树> <输出目录>`；测试源
  `code/host/host_test_fonts.cpp`。每个测试名在独立进程运行（`test <name>`）。
- 测试：`font0_ff`、`font0_fe`、`font0_ascii`、`glcd_custom_end`、`ascii8x16_ff`、
  `ascii8x16_fe`、`fixed_custom_end`、`bdf_oob`、`bdf_valid`、`shift_mapping`、`normal_mix`。
  自定义 GLCD/FixedBMP 表 `start=32,end=200`；自定义 BDF 索引 `{0x41,0x42,0x43}`。

结果：

| 测试 | head | base |
| --- | --- | --- |
| `font0_ff` (Font0 0xFF) | PASS (hash 相同) | ASan global-buffer-overflow READ `lgfx_fonts.cpp:223`, exit 134 |
| `glcd_custom_end` | PASS | ASan global-buffer-overflow READ `lgfx_fonts.cpp:223`, exit 134 |
| `ascii8x16_ff` | PASS | ASan global-buffer-overflow READ `lgfx_fonts.cpp:309`, exit 134 |
| `fixed_custom_end` | PASS | ASan global-buffer-overflow READ `lgfx_fonts.cpp:309`, exit 134 |
| `bdf_oob` | PASS | ASan global-buffer-overflow READ `lgfx_fonts.cpp:390`, exit 134 |
| `font0_fe` / `ascii8x16_fe` | PASS | PASS（hash 与 head 相同） |
| `font0_ascii` / `shift_mapping` | PASS | PASS（hash 与 head 相同） |
| `bdf_valid` / `normal_mix` | PASS (`bb914d3e` / `2ed51903`) | PASS（hash 与 head 相同） |

### 虚拟设备验证（Device Service，sticks3 / esp32sim）

- 先查实时设备列表：`sticks3` 为 `ESP32-S3-PICO-1-N8R8`、`esp32sim`、`simulated`、可创建，
  显示 ST7789P3 135x240；`device-profile.txt` 同时记录当前无 ESP32-S31 profile，P4 profile 为
  `corep4x`（ST7102）与 `tab5`（ST7121/ST7123），均为 MIPI DSI 面板。
- ESP-IDF v6.1 工程（esp32s3，8 MiB DIO flash，8 MiB OPI PSRAM 80 MHz），
  `EXTRA_COMPONENT_DIRS` 指向 base / head 未修改的 M5GFX 源码；`idf.py set-target esp32s3`、
  `idf.py build`，再 `esptool merge-bin` 合并到 `0x0/0x8000/0x10000`。
- 探针源码 `code/fw/main.cpp`：在 M5GFX 自动识别的 M5StickS3 上运行字体检查与显示 DMA 填充
  （整屏 16-bit 填充 >32KB，加子区域填充），通过 `code/run_device.py` 上传、创建会话、读串口/帧。

结果：

- **head**：`PR483 init=1 board=26 width=135 height=240 lgfx=1.3.2`；全部字体检查 PASS，
  `PR483 SPI_DMA_FILL PASS`，`PR483 SUMMARY fail=0`，`PR483 DONE`；最终帧 135x240 为绿色条
  （sha256 `88e41587...`）。
- **base**：`PR483 SUMMARY fail=4`，`PR483 DONE`（未崩溃）；失败 4 项：
  - `font0_ff`：base 哈希 `1c85693a`，head/预期 `76efddc5`；
  - `glcd_custom_end_dummy`：base `2894c008`，head `6d69f5d5`；
  - `ascii8x16_ff`：base `4fe3b0da`，head `76efddc5`；
  - `fixed_custom_end_dummy`：base `d6615352`，head `cd8aef09`。
  正常路径 `font0_shift`、`ascii8x16_shift`、`bdf_valid`、`normal_mix`（`bfd957ff`）在 base/head
  上哈希一致；`SPI_DMA_FILL PASS`（S3 上 `alignof(dma_desc_t)=4`，base 与 head 分配对齐相同）。
- 会话：head `6e158dadfbeb451e963a1a3fc52491d4`，base `030628f772fa4159922394a1ff98a2c7`。

### 目标编译与 AXI 对齐静态检查

- 最小 ESP-IDF 工程 `code/target_check/main.cpp` 引用 `Bus_SPI.hpp` 并静态断言：
  AXI 目标定义 `LGFX_SPI_DMA_DESC_ALIGN8`、`alignof(dma_descriptor_align8_t)==8`、
  `sizeof==16`；非 AXI 目标 `alignof(dma_descriptor_t)==4`。
- `esp32p4`：`idf.py set-target esp32p4 && idf.py build` 通过。
- `esp32s31`：`idf.py --preview set-target esp32s31 && idf.py --preview build` 通过；对生成的
  `lgfx_v1_platforms.cpp.obj` 执行 `riscv32-esp-elf-nm` 可见 `U heap_caps_aligned_alloc`。
- PR CI 在抓取时为 38/38 pass（`evidence/ci-summary.txt`）。

## 影响面与兼容性

- 字体改动使越界字符回到 dummy 或回绕后的合法字形；在范围内字符（含 `cp437` 经典偏移
  176..254）的渲染哈希与 base 一致，正常文本无回归。
- DMA 改动只影响描述符/队列分配的对齐参数；GDMA（非 AXI）芯片 `alignof(dma_desc_t)=4`，
  与旧 `heap_caps_malloc` 的对齐要求一致；AXI 芯片强制 8 字节对齐。`heap_caps_aligned_alloc`
  对 size 按 alignment 向上取整，内存占用仅有可忽略的字节级增加；所有分配 size 均 >= 1。
- 未修改任何上游代码，PR 保持 OPEN；评审只读，无回滚需求。

## 未覆盖项与风险

- `hardware validation`：`NOT RUN`；无实体设备，未测实机面板时序、DMA 波形或 AXI 错误中断。
- AXI 8 字节对齐缺陷的 `OUT_DSCR_ERR` 挂死：`NOT RUN`。实时设备列表无 ESP32-S31 profile；
  ESP32-P4 profile 使用 MIPI DSI 面板，且 P4 内部 SRAM 经 L1 cache（`MALLOC_CAP_DMA` 对齐 ≥ cache line），
  无法复现仅 4 字节对齐的场景；该部分仅做 esp32s31/esp32p4 构建、静态断言与 IDF 源码核对。
- ESP-IDF 5.1.6 / Arduino 多版本矩阵未本地重跑，由 PR CI 38/38 覆盖。
- 其他芯片/面板的 DMA 队列与 SCT 路径未逐一运行时覆盖；StickS3 虚拟设备覆盖 S3 显示 DMA 填充。
- `Bus_SPI.hpp:29` 注释已过时（非阻塞文档项）。
