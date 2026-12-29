# M5GFX #482 评审报告

## 问题来源与目标

外部 PR [m5stack/M5GFX#482](https://github.com/m5stack/M5GFX/pull/482)（作者 `ainyan03`，英文，
OPEN）包含两个提交：

1. `1cda60b5`：`writePixels()` / `writePixelsDMA()` 的 3 个重载与 `writeIndexedPixels()` 在
   `len < 1` 时提前返回，避免长度 0 或 -1 转成 `uint32_t` 后在面板/sprite 复制循环中回绕。
2. `7704769d`：`scroll()` 在 `w < 1 || h < 1`（含滚动量等于或超过滚动区）时，于
   `startWrite()` / `endWrite()` 内调用 `writeFillRectPreclipped()` 清空整个滚动区，忽略
   clip rect，并去掉 `copyRect()` 前冗余的 `if (w && h)`。

base：`51114dee0a17cf212f521151754777d6287c2b19`（develop）；head：
`7704769d248e3880407e4da8298e6f3d0facd802`；diff 2 文件 +13/-12。目标是在可复现的
运行时与主机路径上验证修复、确认正常路径无回归，并如实标注边界。

## 假设与结论

- 假设 1：`len < 1` 的面板拷贝循环回绕会在 sprite 上产生越界读写甚至 panic。已验证：
  base 在 host ASan 下 `write_zero` 触发 `AddressSanitizer: BUS`（`write`，
  `Panel_Sprite::writePixels` `LGFX_Sprite.inl:401`），`write_negative` 触发
  `heap-buffer-overflow` `WRITE of size 2`；StopWatch 基线设备上 `len=0` 的 sprite 路径在
  旧逻辑中进入 `--length` 无符号回绕；head 的 `len=0/-1` 全部提前返回。
- 假设 2：`dy == scroll height && dx != 0` 时旧 `scroll()` 仍执行 `copyRect` 之后的填充，
  `writeFillRectPreclipped(..., h=0)` 的零高度在 sprite 多像素路径中使 `while (--h)` 回绕，
  并在非边界滚动区多写一行像素；超过滚动区且存在更小 clip rect 时旧路径只清 clip 内区域。
  已验证：base 在 StopWatch 上 `scroll_edge_display` 在滚动区下一行 `y=90, x=30..32` 留下 3 个
  白点，`scroll_beyond_clip_display` 4400 个像素不符，`scroll_beyond_clip_sprite` 18 项失败，
  随后 `scroll_edge_sprite` panic（`StoreProhibited`，符号化到
  `LGFXBase::scroll` `LGFXBase.cpp:1818` → `Panel_Sprite::writeFillRectPreclipped`
  `LGFX_Sprite.inl:212`）；head 全部通过。
- 结论：两处修复与标题/正文声明一致，未发现阻塞合并的问题；建议合并。

## 代码位置核对

- `src/lgfx/v1/LGFXBase.hpp:342-348`：三个 `writePixels` 与三个 `writePixelsDMA` 重载在
  `create_pc_fast()` / `_panel->writePixels()` 前 `if (len < 1) return;`。
- `src/lgfx/v1/LGFXBase.hpp:378-383`：`writeIndexedPixels()` 在构造 `pixelcopy_t` 前
  `if (len < 1) return;`。
- `src/lgfx/v1/LGFXBase.cpp:1780-1821`：`scroll()` 的 `w < 1 || h < 1` 分支；空滚动区
  `_sw < 1 || _sh < 1` 直接返回，非空时 `startWrite(); writeFillRectPreclipped(...); endWrite();`
  后返回；其后 `startWrite()` 内直接 `_panel->copyRect(...)` 无冗余 `w && h` 判断。
- 交叉核对：`setScrollRect()` 已把滚动区裁剪到面板范围内；旧分支 `writeFillRect()` 走
  `_clipping()` 会受 clip rect 限制且无 `startWrite()`，而 `scroll()` 其余路径使用
  `writeFillRectPreclipped()` 与 `_panel->copyRect()` 忽略 clip rect，新分支与其余路径一致。
- `Panel_FrameBufferBase::writePixels()` / `Panel_Sprite::writePixels()` 的参数为 `uint32_t`；
  `int32_t` 负长度传入即转为巨大无符号值，提前返回确实必要。

## 执行环境与命令

### Host ASan 对照

- 编译器：Apple clang 21.0.0 arm64；参数 `-std=c++14 -g -O1 -fsanitize=address
  -fno-omit-frame-pointer`；链接 headless SDL 计时桩，无窗口。
- 构建：`./code/host/build_host.sh <M5GFX base或head树> <输出目录>`（等价于
  `build_host.sh` 内逐文件编译 `LGFXBase.cpp`、`lgfx_v1*.cpp` 等库源 + `host_test.cpp`）。
- 运行：每个测试名在独立进程运行；`test <name>`，覆盖：
  `write_valid`、`write_zero`、`write_negative`、`scroll_edge`、`scroll_edge_rot`、
  `scroll_beyond_clip`、`scroll_fb`、`scroll_normal`。
- 覆盖 8/16/24-bit（`rgb565_2Byte`、`rgb888_3Byte`、`rgb332_1Byte`）、全部 8 个旋转、
  `LGFX_Sprite` 与 `Panel_FrameBufferBase`、`writePixels`/`DMA`/`pushPixels`/`pushPixelsDMA`/
  `writeIndexedPixels` 的 0 与 -1 长度、以及内部滚动区/更小 clip rect 等边界。

结果：

| 测试 | head | base |
| --- | --- | --- |
| `write_valid` | PASS | PASS |
| `write_zero` | PASS | ASan `BUS` (`copy_rgb_fast` via `Panel_Sprite::writePixels`, exit 134) |
| `write_negative` | PASS | ASan `heap-buffer-overflow` (`WRITE of size 2`, exit 134) |
| `scroll_edge` (rot=0) | PASS | ASan `heap-buffer-overflow` (`LGFXBase.cpp:1818`, exit 134) |
| `scroll_edge_rot` (rot=1) | PASS | PASS（旋转面板交换零宽/高，未写脏行；另一路径由 `scroll_edge` 覆盖） |
| `scroll_beyond_clip` | PASS | FAIL failures=360 |
| `scroll_fb` | PASS | FAIL failures=4269 |
| `scroll_normal` | PASS（digest `65a5ddb5`） | PASS（digest `65a5ddb5`） |

### 虚拟设备验证（Device Service）

- 先检查实时设备列表：`stopwatch` 为 `esp32sim`、`simulated`、支持创建，显示为 CO5300
  466x466 圆形；运行时 M5GFX 自动识别为 `board_M5StopWatch`（board=30），宽高 466x466，
  lgfx=1.3.2（`evidence/device-profile.txt`）。
- 使用独立 ESP-IDF v6.1 工程（esp32s3，16 MiB DIO flash，8 MiB OPI PSRAM 80 MHz），
  `EXTRA_COMPONENT_DIRS` 指向 base / head M5GFX 源码（未改库源码，目录名 M5GFX），
  `idf.py set-target esp32s3 && idf.py build`，再用 `python -m esptool --chip esp32s3 merge-bin`
  在 `0x0 bootloader`、`0x8000 partition-table`、`0x10000 app` 生成 merged 镜像。
- 通过 Device Service 上传 merged 镜像、创建 `stopwatch`/`esp32sim` 会话、轮询串口、
  读取退出前帧并停止会话；具体 session/固件 SHA 见 `evidence/virtual-device-summary.json`。
- 固件内 8 项检查：`write_valid`、`scroll_normal_display`、`scroll_edge_display`、
  `scroll_beyond_clip_display`、`scroll_beyond_clip_sprite`、`scroll_edge_sprite`、
  `write_zero`、`write_negative`。

结果：

- **head**：`PR482 SUMMARY tests=8 fail=0`、`PR482 DONE`；8 项全部 PASS，包括 sprite/display
  上的 `len=0` 与 `len=-1`、`scroll_edge`（`dx=3, dy=height`）不写出滚动区、以及更小
  clip rect 下超过滚动范围时完整清空滚动区；最终帧 466x466 为 8 条绿色通过条
  （sha256 `b4ff65568c33759a3b6bfe37466f8cd16bd5c9de50dd25524da2568c1ce6d2d3`）。
- **base**：`write_valid` 与 `scroll_normal_display` 通过（正常路径无回归）；随后：
  - `scroll_edge_display` FAIL：滚动区 `(30,30,80,60)` 下方 `y=90` 的 `x=30..32` 被写成白色
    （3 个滚动区外像素，来自 `h=0` 的零高度填充）；
  - `scroll_beyond_clip_display` FAIL：`4400` 个像素不符，clip rect 外的滚动区未清空；
  - `scroll_beyond_clip_sprite` FAIL：`failures=18`（8/16/24-bit × 2 旋转 × 3 方向的 284
    像素/组合不符）；
  - `scroll_edge_sprite` panic：`Guru Meditation Error: StoreProhibited`，backtrace 符号化为
    `Panel_Sprite::writeFillRectPreclipped` `LGFX_Sprite.inl:212` ← `LGFXBase::scroll`
    `LGFXBase.cpp:1818`；`h=0` 进入 sprite 多像素路径后 `while (--h)` 无符号回绕导致越界写；
    未到达 `write_zero`/`write_negative` 与 `PR482 DONE`。

### CI 与代码级检查

- PR head 的 GitHub CI 检查全部通过：38/38 `pass`（`evidence/ci-summary.txt`）；本地未重跑
  Arduino CLI 全矩阵，仅由 CI 覆盖。
- 代码级核对过 base/head diff、滚动区坐标/裁剪关系、`startWrite()`/`endWrite()` 配对、
  `normal` 路径 digest 一致性；`writeIndexedPixels()` 等入口的 `len < 1` 检查均在
  `create_pc_fast()` 前。

## 影响面与兼容性

- 改动只涉及 `LGFXBase` 的内联像素写入入口与 `scroll()` 边缘分支；正常长度像素写入与正常
  范围滚动输出与 base 一致（host digest `65a5ddb5` 与虚拟设备正常滚动通过）。
- `writePixels` 等忽略 `len <= 0` 是防御性行为，避免调用方传入 0/负长度时越界；
  `pushPixels`/`pushPixelsDMA` 仍保持 `startWrite()`/`endWrite()` 成对调用（无效长度时
  写入口直接返回，画布不变）。
- 未修改任何上游代码，PR 保持 OPEN；无回滚需求（评审只读）。

## 未覆盖项与风险

- `hardware validation`：`NOT RUN`；无实体设备，未测实机面板时序/波形。
- LCD 面板事务路径：本次虚拟设备运行在 M5StopWatch 帧缓冲面板（`Panel_AMOLED_Framebuffer`）
  上；`scroll()` 为 LCD 面板补上的 `startWrite()`/`endWrite()` 行为只做代码级核对，未在
  独立 LCD profile 上运行时验证。
- SPI LCD、EPD、M5HDMI 等其他面板实现未逐一运行时覆盖。
- `writePixelsDMA()` 合法长度下的真实 DMA 传输与完成时序不在本次缺陷范围，未单独验证。
- 本地仅构建 ESP-IDF v6.1 esp32s3；Arduino 多版本矩阵由 PR CI 覆盖。
