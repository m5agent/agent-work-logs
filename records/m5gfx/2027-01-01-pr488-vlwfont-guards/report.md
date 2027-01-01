# M5GFX #488 VLWfont 查找防护与状态复位评审报告

## 问题来源与目标

外部 PR [m5stack/M5GFX#488](https://github.com/m5stack/M5GFX/pull/488)（作者 `ainyan03`，英文，
处理时 OPEN、0 评论、0 review）针对 `VLWfont` 做了三类修复：

1. `VLWfont::getUnicodeIndex()` 防护空 `gUnicode`、`gCount == 0`、`std::lower_bound`
   返回 `end` 的解引用与空 `index` 输出指针，未命中时保持 `*index` 不变。
2. `VLWfont` 标量字段默认初始化；`unloadFont()` 清零 `gCount` 与全部度量字段；
   `loadFont()` 先释放旧状态，检查空 `data`、24 字节文件头和 28 字节字形头短读，
   分配/读取失败时清理，并在加载全部完成后才置 `_fontLoaded = true`。
3. 换 `DataWrapper` 重载时关闭旧 wrapper；同一 wrapper 重载不关闭。

base：`6af6163f75af2117a869dcd0f9178298c6a10b1d`（develop）；head：
`21487146142b1e92a330f6b6765f58cd8ba1a48e`；diff 2 文件 +35/-15。

## 结论

三类改动均正确、与描述一致，未发现阻塞合并的问题。正常 VLW 字体渲染在 base/head 上哈希一致
（`52fe8d45`），虚拟设备最终帧 SHA256 一致（`ea30b077...`）。

非阻塞说明：`VLWfont::loadFont()` 仍假设调用前 wrapper 位于偏移 0。上层
`LGFXBase::load_font()` 在调用前执行 `data->seek(0)`，`BFFfont::loadFont()` 内部也调用
`seek(0)`；但直接对已加载的同一 `VLWfont` 不 `seek(0)` 重载时，head 因读到尾部 bitmap
数据而返回 false 并关闭 wrapper，base 则把尾部数据当字形头继续并返回 true。建议在
`loadFont()` 起始处补 `seek(0)` 或明确该契约。

证据等级：`virtual-device validation`（esp32sim StickS3）＋ `host-level test`（Apple clang
ASan A/B）＋ `code-level verification`。`hardware validation`：`NOT RUN`。

## 代码位置核对

- `src/lgfx/v1/lgfx_fonts.cpp:1999-2006`：`getUnicodeIndex()` 改为
  `if (!gUnicode || !gCount || gUnicode[gCount - 1] < unicode) return false;`，
  对 `poi == &gUnicode[gCount] || *poi != unicode` 提前返回 false，并在写 `*index` 前判空。
- `src/lgfx/v1/lgfx_fonts.cpp:1975-1997`：`unloadFont()` 先清 `_fontLoaded`、`gCount` 与六个
  度量字段，再释放五张字形表并通过 `preRead/close/postRead` 关闭 `_fontData`。
- `src/lgfx/v1/lgfx_fonts.cpp:2037-2134`：`loadFont()` 对相同指针先置 `_fontData = nullptr`
  避免 `unloadFont()` 关闭同 wrapper，然后调用 `unloadFont()`；`data == nullptr` 返回 false；
  头部与每个字形头检查 `read() < 预期字节`，失败统一 `unloadFont()`；分配失败同样清理；
  `_fontLoaded = true` 移到循环完成后（`:2129`）。
- `src/lgfx/v1/lgfx_fonts.hpp:311-317`：`gCount`、`yAdvance`、`spaceWidth`、`ascent`、
  `descent`、`maxAscent`、`maxDescent` 默认初始化为 0。
- 调用点：`src/lgfx/v1/lgfx_fonts.cpp:2010,2151,2158` 的
  `updateFontMetric()`/`drawChar()` 只在返回 true 时使用 `index`，未命中不改写 `*index`
  不改变现有调用逻辑。

## 执行环境与命令

### Host ASan A/B

- 编译器：Apple clang 21.0.0 arm64；`-std=c++14 -g -O1 -fsanitize=address
  -fno-omit-frame-pointer`；无窗口 SDL 计时桩。
- 构建：`code/host/build_host.sh <M5GFX base 或 head 树> <输出目录>`；测试源
  `code/host/host_test_vlw.cpp`。每个测试名在独立进程运行（`test <name>`），共 12 项：
  `default_lookup`、`lookup_loaded`、`zero_count`、`short_header`、
  `truncated_glyph_table`、`null_data`、`same_wrapper_reload`,
  `same_wrapper_reload_no_seek`、`different_wrapper_reload`、`failed_reload_resets`、
  `short_bitmap_load`、`render`。
- 结果：

| 测试 | head | base |
| --- | --- | --- |
| `default_lookup` | PASS（null/0 查找返回 false，`*index` 不变） | ASan SEGV READ `lgfx_fonts.cpp:1994`，exit 134 |
| `lookup_loaded` | PASS（命中/未命中/空 index 均符合） | 未命中改写 `*index`；空 index SEGV WRITE `:1996`，exit 134 |
| `zero_count` / `short_header` | PASS（返回 false，全状态清零，关闭 wrapper 一次） | 返回 false 但残留度量/`_fontData`，未关闭 wrapper |
| `truncated_glyph_table` | PASS（第二字形头 4/28 字节 → false，清理并关闭） | 返回 true，旧状态/表保留，未关闭 wrapper |
| `null_data` | PASS（返回 false，关闭旧 wrapper 一次） | `data->read` 空指针 SEGV READ `:2033`，exit 134 |
| `same_wrapper_reload`（`seek(0)` 后） | PASS（close 次数 0） | PASS |
| `same_wrapper_reload_no_seek` | INFO：false，关闭 wrapper 一次 | INFO：true（把尾部 bitmap 当头部） |
| `different_wrapper_reload` | PASS（旧 close=1，新 close=0） | 旧 close=0（FAIL） |
| `failed_reload_resets` | PASS（全状态清零，两 wrapper 各 close=1） | 残留 `_fontLoaded=1`/表/度量，wrapper 未关 |
| `short_bitmap_load` | PASS（头部检查通过） | PASS |
| `render` | PASS（hash `52fe8d45`） | PASS（hash `52fe8d45`） |

### 虚拟设备验证（Device Service，sticks3 / esp32sim）

- 先查实时设备列表：共 45 个 profile；`sticks3` 为 `ESP32-S3-PICO-1-N8R8`、`esp32sim`、
  `peripheral_status=simulated`、可创建，显示 ST7789P3 135x240。
- ESP-IDF v6.1 工程（esp32s3，8 MiB DIO flash，8 MiB OPI PSRAM 80 MHz），组件直接指向
  base/head 未修改的 M5GFX 源码；`idf.py set-target esp32s3`、`idf.py build`，再
  `esptool merge-bin` 合并到 `0x0/0x8000/0x10000`。
- 探针 `code/fw/main.cpp`：构造 3 字形（0x41/0x43/0x45）的 VLW 字体，检查有效加载/度量/查找、
  未命中 `*index` 不变、zero-count 重载复位、截断字形表、不同 wrapper 重载、失败重载复位、
  同 wrapper `seek(0)` 重载，并在屏幕用加载的 VLW 字体渲染字形；通过 `code/run_device.py`
  上传、创建会话、读串口/帧。
- 结果：
  - **head**（session `98761a38767342d19d21a0f8e65d81f1`）：
    `PR488 init=1 board=26 width=135 height=240 lgfx=1.3.3`；
    `PR488 INFO truncated_load_ret=0 close_calls=1`；
    `reset_*` 均为 `gCount=0 yAdv=0 space=0 asc=0 desc=0 maxAsc=0 maxDesc=0 tables=00000 fontLoaded=0 fontData=0`；
    `PR488 SUMMARY fail=0`，`PR488 DONE`；最终帧 135x240 SHA256
    `ea30b077eb588870f98b140eb008cebcd5b69af5935ab9798e1332bf9049afab`。
  - **base**（session `7079970f794a464f9d78572d73f551ee`）：
    `PR488 init=1 board=26 width=135 height=240 lgfx=1.3.3`；
    `PR488 INFO truncated_load_ret=1 close_calls=0`；
    `reset_zero_count`/`reset_truncated_table`/`reset_failed_reload` 均为
    `yAdv=12 space=3 asc=10 desc=2 maxAsc=10 maxDesc=2 tables=11111 fontLoaded=1 fontData=1`；
    `PR488 SUMMARY fail=25`，`PR488 DONE`；最终帧 135x240 SHA256 与 head 一致。
  - base/head 正常 VLW 字体渲染哈希均为 `52fe8d45`。

### PR CI

- 抓取时 35 pass / 3 pending / 0 fail（`evidence/ci-summary.txt`），覆盖 ESP-IDF 5/6 与
  Arduino-ESP32 多版本、多目标；本地未逐个重跑。

## 影响面与兼容性

- 查找未命中不再写 `*index`：库内调用点都在 false 时忽略 `index`，行为安全；外部直接调用者
  若依赖未命中时的插入位置，需要自行用 `lower_bound`。
- 失败加载会立即释放旧字体并关闭传入的 `DataWrapper`；正常加载后仍由 `unloadFont()`/析构
  关闭，上层 `LGFXBase::load_font()` 失败分支也会销毁运行时字体，无二次 close。
- 实机渲染路径未被修改；只影响错误/边界与重载状态处理。评审只读，未修改上游代码，PR 保持 OPEN。

## 未覆盖项与风险

- `hardware validation`：`NOT RUN`；无实体设备，未在实机验证 VLW 字体加载/显示。
- 分配失败路径（`heap_alloc*` 返回空后的清理）：只做代码级核对，未注入 OOM 运行时验证。
- ESP-IDF/Arduino 多版本多目标矩阵：仅 PR CI 结果，本地只构建 ESP-IDF v6.1 esp32s3。
- 同一 wrapper 不 `seek(0)` 直接重载的行为边界见结论中的非阻塞说明。
