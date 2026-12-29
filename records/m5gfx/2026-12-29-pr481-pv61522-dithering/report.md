# M5GFX #481：PV61522 六色电子纸 mode-aware dithering 只读评审报告

## 背景

- 来源：[m5stack/M5GFX#481](https://github.com/m5stack/M5GFX/pull/481)，作者 `thomas-top`，
  base `develop`／`51114dee0a17cf212f521151754777d6287c2b19`，head
  `28f98e810bc09ddface3308f1db2e9dd132a4bc4`，1 提交、3 文件、+1128/-34。
- 现象或需求：为 PV61522 六色电子纸增加 mode-aware 量化与误差扩散；`epd_quality` 使用完整
  误差扩散与标定六色调色板，`epd_fast` 使用 LUT 简化扩散，`epd_text` 增加文字边缘保护，
  `epd_fastest` 与基本绘图保持原始最近色映射；支持跨行/横向分块连续扫描、透明像素保留与
  分配失败回退；抖动实现对 PV61522 私有。
- 目标：只读验证实现正确性、回归与边界；不修改上游、不 push、不关闭 PR，发一条英文评审回复。

## 结论

- 状态：`PASS`（`host-level test` + build/`code-level verification`；硬件与虚拟设备 NOT RUN）。
- 关键判断：代码改动自洽，未发现阻塞项。`Panel_PV61522` 仅在 `CONFIG_IDF_TARGET_ESP32S3`
  下编译并由 `board_M5PaperColorMax` 使用；不影响其他面板或公开 API。
- 改动范围：`Panel_PV61522.hpp`（+29）、`Panel_PV61522.inl`（+370/-34）、新增
  `Panel_PV61522_dither.inl`（+729）。

## 证据

### 代码或配置

- 初始化/缓冲：`Panel_PV61522.inl:73-99` 分配 `_fs_row`（`3*(max_dim+2)` 个 `int16_t`，
  1600 宽时 9,612 B）与 `_fs_lines`（`3*1600` 个 `swap565_t`，9,600 B），合计 19,212 B
  （18.76 KiB）；任一块失败会同时释放并回退最近色；析构释放两块。
- 流状态机与绘图入口：`:167` `fs_finish`、`:185` `fs_process_row`、`:219` `fs_begin`、
  `:261` `fs_feed_chunk`、`:303` `writeFillRectPreclipped`、`:322` `writeImage`、
  `:421` `writePixels`；`:67` `setRotation`、`:464` `readRect`、`:621` `refresh` 均先收尾
  未决流。
- 算法：`Panel_PV61522_dither.inl:17` 标定六色调色板与 wire code 映射；`:95`
  `pv_match_quality` 线性评分；`:489` `pv_apply` 颜色修正与误差；`:543` `pv_text_protect`
  文本保护；`:645` `pv_fs_scan_row` 蛇形扩散核心；`:718` `pv_fetch_chunk` 透明掩码。
- 回归保护：`epd_fastest` 和基本绘图走 `pv_nearest_wire`/`pv_match_original`；旋转坐标经
  `_rotate_pos` 映射；`epd_mode_t` 在当前枚举仅有 4 值，switch 全覆盖。

### 执行

- 环境：macOS arm64；`g++`（Apple clang 21.0.0）`-std=c++11 -O2`；Arduino CLI 1.6.0 +
  M5Stack esp32 core 3.3.10-a；SDL2 2.32.72。
- 命令（可重建，见 `code/run.sh`）：

```bash
./code/run.sh /path/to/M5GFX/checkout-at-PR-head
python3 .github/scripts/check_inl_sources.py ... --compile g++ -std=c++17 -DLGFX_SDL -Isrc $(sdl2-config --cflags)
arduino-cli compile --fqbn m5stack:esp32:m5stack_papercolor --libraries <libs> --output-dir <out> sketch
```

- 结果：
  - Host harness：476 checks / 0 failures（`evidence/host-harness-output.txt`）。
  - LUT 校验：`pv_fast_lut` 4096 项、`pv_smooth_lut` 257 项、`pv_rcp_lut` 254 项与公式逐一一致。
  - 最近色映射：全部 65,536 个 RGB565 输入与 base 的 `pv_color_code` 结果一致。
  - 连续性：`quality`/`text`/`fast` 下整图 vs 逐行 `writeImage` vs 横向 chunk（7/32/64）vs
    上下相邻等宽两次调用，输出字节级一致；`writePixels` 与 `writeImage` 四种模式均一致。
  - 旋转：0..3 旋转下同一逻辑像素输出一致，未覆盖区域保持哨兵值。
  - 透明度：quality/text/fast 下（整图与逐行 chunk）透明像素保持哨兵 `4` 不变，非透明像素全部
    写入合法 wire code，后续行继续处理。
  - 模式切换/旋转/填充：未显式刷新时切换模式或调用 `writeFillRectPreclipped`/`setRotation`
    与显式刷新后的输出一致；基本填充使用原始最近色。
  - 文本保护：黑白 1/2 像素线条测试中边缘与相邻白行保持精确黑/白。
  - 分配失败：第 2/3 次 PSRAM 分配失败时两块缓冲均为空、仅保留 `_buf`、回退最近色输出与
    参考一致，销毁后无泄漏。
  - 本地 SourceCheck：4 hubs / 3 standalone / 50 `.inl`，`OK`。
  - 本地 S3 Arduino 构建：最小 M5GFX sketch 编译通过（program 527,287 B，globals 24,224 B）。
  - PR CI：38/38 `SUCCESS`（Arduino 21/21、ESP-IDF 15/15、SourceCheck 1/1、WeCom 1/1）。
- 虚拟设备可用性实时检查：45 个 profile；`papercolor` profile 为 400×600 E Ink Spectra 6、
  `ESP32-S3R8`、`esp32sim`、simulated；无 `papercolor-max`/PV61522/1200×1600 profile。
  M5GFX 源码中 `board_M5PaperColor` 走 `Panel_ED2208`，`board_M5PaperColorMax` 才走
  `Panel_PV61522`，故现有 profile 无法执行本 PR 路径。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 本地 SourceCheck OK + 本地 Arduino S3 sketch 构建通过；PR CI 38/38 SUCCESS |
| host-level test | `PASS` | 实际 head 面板实现 + 最小 host stub，476 checks / 0 failures |
| data_behavior | `PASS` | 逐像素 wire code / 流连续性 / 透明 / 旋转 / 分配失败回退回归 |
| virtual-device validation | `NOT RUN` | 实时列表无 `papercolor-max`/PV61522 profile；`papercolor` 为不同面板路径 |
| hardware validation | `NOT RUN` | 无 M5PaperColorMax / PV61522 实机 |
| visual_or_physical | `NOT RUN` | host harness 不测量真实色彩/波形/刷新光学表现 |

## 验证边界

- Host harness 用最小 stub 替换面板外设总线、FreeRTOS 信号量、PSRAM 分配器与 `pixelcopy_t`；
  面板与抖动算法文件逐字取自 PR head。它验证 wire code、缓冲状态与回归一致性，不等价于
  虚拟设备或实机验证。
- 标定调色板与颜色补偿系数的实际视觉效果、六色墨水在 PV61522 上的真实颜色、刷新波形与温度
  读取均未验证，需实机 M5PaperColorMax/同面板设备确认。
- 未新增仓库内测试；如作者希望 CI 持续保护该状态机，可考虑加入 host 回归用例（非阻塞）。

## 风险与回滚

- 只读评审：未修改、未 push、未关闭上游 PR；无不可逆操作。
- 行为面：`epd_quality` 是面板默认模式，合入后默认图像渲染从最近色映射变为误差扩散；这是
  PR 的预期功能变化，但会改变既有 PaperColor Max 的默认输出外观，需实机确认后再合入。
