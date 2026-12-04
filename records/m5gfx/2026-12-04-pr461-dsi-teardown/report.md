# M5GFX #461：Panel_DSI 销毁时删除 DPI panel 并释放缓冲

- 日期：2026-12-04（UTC）
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- PR：[m5stack/M5GFX#461](https://github.com/m5stack/M5GFX/pull/461)，作者 ainyan03，英文，OPEN → MERGED
- Base：`5b12dd55d3f3b09999b6467819b82a3e11c3370c`
- Head：`a625d4c6fc1008de68745d35abe9168388641f72`
- 合并：`6d51af9829ec72b7393f604c34ea8b363e81f419`（2026-12-04T05:13:09Z，lovyan03）
- 改动：6 文件，+150 / -26

## 1. 背景与现象

`Panel_DSI`（以及 `Panel_LT8912B`）原先没有析构路径。销毁显示对象后，DPI panel、PSRAM
中的帧缓冲、行表以及 DSI bridge 中断都留在原处，第二次创建显示时
`esp_lcd_new_panel_dpi()` 无法再分配 DSI_BRIDGE 中断，报
`No free interrupt inputs for DSI_BRIDGE interrupt`。作者还描述了实机上先停视频流再关屏
导致的渐隐/残影。

## 2. 根因

IDF 的 DPI panel 自己持有 DSI_BRIDGE 中断和帧缓冲：

- `esp_lcd_new_panel_dpi()` 里 `esp_intr_alloc(... brg_irq_id ...)`；
- `dpi_panel_del()` 里 `esp_intr_free(brg_intr)` 并 `free(fbs[i])`。

M5GFX 的 `Bus_DSI` 没有析构/释放路径，所以销毁 `M5GFX` 时 DSI bus 结构会泄漏，但
DSI_BRIDGE 中断是**每个 DPI panel 一份**；不调用 `esp_lcd_panel_del()`，中断就不会归还，
下一次 panel 创建必然失败。这与 base 串口现象一致。

## 3. 改动范围（阅读结论）

1. 新增 `~Panel_DSI()` / `~Panel_LT8912B()` 调用的 `release_panel()`：先清空帧缓冲
   aliases，再按配置关屏，最后 `esp_lcd_panel_del()`；只有删除成功才释放行表和
   refresh 通知块。
2. IDF 6.x 先 `esp_lcd_dpi_panel_disable_dma2d()`，因为 `dpi_panel_del()` 在 DMA2D
   copy handle 存在时返回 `ESP_ERR_INVALID_STATE`；删除结果单独决定是否保留 panel。
3. 关屏序列：背光 0 → `DISPOFF` → 20 ms → `SLPIN` → 120 ms；任一命令失败则保留
   视频流而不是停流。
4. `releaseBus()` 只释放 bus；若 DPI panel 还存在则置 `_dpi_bus_released`，析构时
   跳过删除（删除会读已释放的 DSI bus）。
5. `init()` 在有 DPI panel 残留时返回 false，并在自身失败后清理已创建资源。
6. 拷贝构造/赋值删除；`Panel_LT8912B::getPanelHandle()` 与 `Panel_DSI` 一样，未成功
   init 时返回 nullptr。
7. `M5GFX` 成员顺序调整：panel 声明在 bus/light 之后，析构时先销毁 panel；
   `_adopt_detected_parts()` 也先 reset 旧 panel 再 reset bus。

## 4. 运行环境与构建

- 主机：macOS arm64，无 ESP32-P4 实机。
- 工具链：arduino-cli 1.6.0；Arduino-ESP32 3.3.13（ESP-IDF 5.5.6）；
  FQBN `esp32:esp32:m5stack_tab5`。
- 库输入：head `a625d4c` → `./libs/M5GFX`；base `5b12dd5` → `./libs-base/M5GFX`。
- 镜像：0x2000 bootloader / 0x8000 partitions / 0xe000 boot_app0 / 0x10000 app，
  `--pad-to-size 16MB`。
- 虚拟设备：本机 Device Service `tab5` profile，`esp32sim`，board `m5stack-tab5`，
  720x1280 DSI，16 MiB flash / 32 MiB PSRAM，支持 frame.png 抓帧。

镜像 SHA256：

| image | SHA256 |
| --- | --- |
| base 5b12dd5, 1 fb | `1c2221266918efa22deccc47a79677dce00cb099287a6e9ac07d40d45c016b7a` |
| PR, 1 fb | `2be0657ddea42f00201cdf2ffbb4364a4d769cc2b43918255371244e04667bd7` |
| PR, 2 fb | `11b37e27e55d1e57c7d62e439da9e340d7563afacbef28abf86baf65e86d745c` |
| PR, 4-cycle loop | `7fc175cfaa9fd75613d730ad014eb4ebaaf51a1797bb3f4bd30790bc78779c75` |

## 5. 执行与证据

### 5.1 base 复现（1 块缓冲）

```
INIT1 ok=1 req=1 count=1 board=22 free_boot=33551856 free=31707892 delta=1843964 ...
FRAME1 first=f800
DESTROY1 freed=0 free=31707892
E (7789) intr_alloc: No free interrupt inputs for DSI_BRIDGE interrupt (flags 0x40E)
E (7789) lcd.dsi: esp_lcd_new_panel_dpi(299): allocate DSI Bridge interrupt failed
INIT2 ok=0 count=0 board=22 free=31707892 handle=0x0 b0=0x0
INIT2_FAIL
```

`DESTROY1 freed=0`：一字节 PSRAM 都没回来；第二次 init 精确复现 PR 描述的故障。
证据：`evidence/base-fb1-serial.txt`。

### 5.2 PR，1 块缓冲

```
INIT1 ok=1 req=1 count=1 board=22 free_boot=33551856 free=31707892 delta=1843964
FRAME1 first=f800
DESTROY1 freed=-1843548 free=33551440
INIT2 ok=1 count=1 board=22 free=31707892 handle=... b0=0x481c2d40
FRAME2 first=07e0
RELEASE_BUS_DESTROY_OK
PROBE_DONE
```

销毁归还 1,843,548 B；第二次 init 分配到同样的 31,707,892 B 可用 PSRAM，画面
从红（f800）变绿（07e0）。`releaseBus()` 后再析构未崩溃，DPI panel 按设计保留。
证据：`evidence/pr-fb1-serial.txt`。

### 5.3 PR，2 块缓冲

```
INIT1 ok=1 req=2 count=2 ... delta=3687180
DESTROY1 freed=-3686764 free=33551440
INIT2 ok=1 count=2 ... free=29864676
FRAME2 first=07e0
```

两块缓冲 + refresh 通知路径同样完整归还，第二次 init 的可用 PSRAM 与第一次完全相同。
证据：`evidence/pr-fb2-serial.txt`。

### 5.4 连续 4 轮 create/draw/destroy

```
CYCLE 1 init=1 free=29864676 heap=561380
CYCLE_FREE 1 free=33551440 heap=569276
CYCLE 2 init=1 free=29864676 heap=561260
CYCLE_FREE 2 free=33551440 heap=569180
CYCLE 3 init=1 free=29864676 heap=561180
CYCLE_FREE 3 free=33551440 heap=569084
CYCLE 4 init=1 free=29864676 heap=561068
CYCLE_FREE 4 free=33551440 heap=568988
```

4 轮全部成功，销毁后 PSRAM 恒定 33,551,440 B；说明帧缓冲和 DSI_BRIDGE 中断每轮都
完整归还。内部 heap 从第 2 轮起每轮少 96 B（569,276 → 569,180 → 569,084 → 568,988），
与 PR 明说未处理的 `Bus_DSI` / `_io_dbi` 泄漏方向一致，属于已披露范围，本次不据此
阻塞。证据：`evidence/pr-loop-serial.txt`。

### 5.5 画面

每次 init 后 `fillScreen()` + `display()`，在串口标记后抓帧。四张帧均为 720x1280、
单一颜色、921,600 像素：

- 第一次 init 后：纯红 (255,0,0)
- 第二次 init 后：纯绿 (0,255,0)

`evidence/frame-analysis.txt`、`evidence/frame-sha256.txt`、四张 PNG。

### 5.6 构建、宿主测试与 CI

- 四个镜像均构建成功。
- `CXX=clang++ sh test/board_detect/run.sh`：34/34 C++ 测试程序通过，exit 0。
- head 上 CI：38 pass / 1 pending（translation unit consistency）/ 0 fail。

### 5.7 IDF 源码核对（code-level）

- v5.5.6：`brg_intr` 在 `esp_lcd_new_panel_dpi()` 分配，在 `dpi_panel_del()` 释放；
  `dpi_panel_del()` 无 DMA2D 拒绝逻辑，总是返回 ESP_OK。
- release/v6.0 与 release/v6.1：`dpi_panel_del()` 在 `fbcpy_handle` 非空时返回
  `ESP_ERR_INVALID_STATE`；`esp_lcd_panel_del()` 直接返回 panel 的 `del()` 结果。
  因此 PR 的“先 disable_dma2d，再以删除结果为准”与 IDF 6.x 契约一致。
  细节与链接：`evidence/idf-delete-checks.md`。

## 6. 非阻塞观察

1. **每轮仍泄漏少量内部 RAM**：销毁后 PSRAM 恒定，但内部 heap 每轮少 96 B，和
   PR 明说未处理的 `Bus_DSI`/`_io_dbi` 泄漏一致。一次性拆除无影响；高频
   create/destroy（例如反复切换显示模式）会缓慢累积。不是本 PR 引入的回归。
2. **析构会阻塞约 140 ms**（20 + 120 ms 关屏等待）。对拆除/模式切换可接受，但调用者
   需要知道它不再是“零耗时”析构。
3. **失败分支保留 panel 时不可再 init**：删除失败后 `getPanelHandle()` 返回 nullptr，
   对象只能丢弃；这是文档化的取舍，不是缺陷。

## 7. 未覆盖项与风险

- 实机 Tab5 未复验（作者称在 5.5.5 / 6.1.1 实机、1/3 块缓冲上验证过）。
- IDF 6.x 运行时未执行：`disable_dma2d()`、删除被拒分支、6.1 关屏序列均为 `NOT RUN`。
- `Panel_LT8912B` 未运行（本机无 LT8912B 机型 profile/实机）。
- DCS 未送达、删除被拒、重检测时替换 panel 三条失败/替换路径未触发。
- 面板真实进入 Sleep In、背光熄灭、残影是否消失无法由虚拟设备观察。
- 销毁与另一任务并发绘图/等待刷新信号量的竞态未覆盖。

## 8. 结论与交付

- 结论：未发现阻塞问题；本 PR 在 Tab5 路径上确实修复了“销毁后 PSRAM 不归还、第二次
  init 因 DSI_BRIDGE 中断耗尽失败”的问题，且可连续重复。
- 证据等级：`virtual-device validation`（Tab5 esp32sim，IDF 5.5.6），另加 IDF 源码的
  `code-level verification`。
- 发布：PR 在回复前已被 lovyan03 合并（合并树 = head），按规则未评论、未关闭、未 push。
