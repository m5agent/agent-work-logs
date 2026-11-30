# M5GFX #456 `setDrawBuffer` 原型报告

## 背景

`m5stack/M5GFX#457` 合入 `develop`（`9505373`）后，issue #456 作者 huntson 确认：

- 在 `M5.begin()` 之前调用 `M5.Display.setBufferCount(2)`，可以申请到两块 DPI 帧缓冲；
- `getPanelHandle()`、`getBuffer(i)` 替代了他们本地的 `num_fbs` 构建补丁和 protected 成员访问；
- 在实机 Tab5 上翻页正常（15 分钟 317 次翻页，最长 18.3 ms，无重启）；
- 唯一还在本地的，是重指 `_lines_buffer` 行表，让 M5GFX 自己的绘制落到正在显示的缓冲；他们希望有一个受支持的
  `setDrawBuffer(i)`。

此前的回复（<https://github.com/m5stack/M5GFX/issues/456>）已确认 `develop` 没有该接口。本次要回答的是**新增的
可行性问题**：一个受支持的绘制目标切换接口是否足以去掉最后这段本地代码，以及它在 Tab5 上的实际行为。

## 原型改动（本地，未合并）

原型基于 `develop` `9505373` 源码副本，只改三处：

1. `Panel_FrameBufferBase.hpp`：新增虚函数
   `virtual bool setDrawBuffer(size_t index) { return false; }`，默认不支持。
2. `Panel_DSI.hpp`：覆盖 `setDrawBuffer`；并让 `getBuffer()` 返回 `_config_detail.buffer`（当前绑定缓冲）。
3. `Panel_DSI.inl`：实现 `setDrawBuffer`：

   ```cpp
   bool Panel_DSI::setDrawBuffer(size_t index)
   {
     if (_lines_buffer == nullptr || index >= 3) { return false; }
     auto ptr = static_cast<uint8_t*>(_frame_buffers[index]);
     if (ptr == nullptr) { return false; }

     const size_t line_length = ((_cfg.panel_width * _write_bits >> 3) + 3) & ~3;
     for (size_t y = 0; y < _cfg.panel_height; ++y) {
       _lines_buffer[y] = ptr;
       ptr += line_length;
     }
     _config_detail.buffer = _frame_buffers[index];
     return true;
   }
   ```

   行表是按物理缓冲**整体重建**的，不是只移动基址指针；这与之前回复里对实现方式的要求一致。

完整 diff 见 `patches/0001-panel-dsi-setdrawbuffer-prototype.patch`（`git apply --check` 通过，但仅供复现，不是提交给上游的补丁）。

## 构建

```bash
arduino-cli compile --fqbn esp32:esp32:m5stack_tab5 --libraries ./libs \
  --build-path probe_setdraw/build probe_setdraw
```

- merged BIN：0x2000 bootloader、0x8000 partitions、0xe000 boot_app0、0x10000 app，`--pad-to-size 16MB`。
- SHA256 `02d529b2d5d8966e5926d56d323a1d0662a684f160b691d3be1572c5fde62fae`，16,777,216 B。
- 探针 `code/probe_setdraw.ino`：`setBufferCount(2)` → `M5.begin()` → 默认绘制 → 切到 1 并 `fillScreen` → 上屏 →
  切回 0 并 `fillScreen` → 上屏 → 越界索引。

## 运行环境

- 本机 Device Service 的 `tab5` profile，`esp32sim`，board `m5stack-tab5`，720x1280，32 MiB PSRAM，16 MiB flash。
- session `3335a4c48d5840188f08f0ac825305f1`。
- runtime commit `4f6d17deff0c635f9b07bdc2c718221bcde8a0d9`，binary SHA256
  `fc51ab6a214f7e77004dcf1f24828f601689a3351ff44d39a3a5a5a61e48ab94`。

## 串口结果

```
BEGIN allocated=2 b0=0x48000a40 b1=0x481c2a80 handle=0x4ff3e520 draw=0x48000a40
DRAW_B0 draw=0x48000a40 equals_b0=1 b0_first=001f b1_csum_before=00000000 b1_csum_after=00000000
DRAW_B1 switched=1 draw=0x481c2a80 equals_b1=1 b1_first=07e0 b0_csum_before=97686000 b0_csum_after=97686000
SHOW_B1
DRAW_B0_AGAIN switched=1 draw=0x48000a40 equals_b0=1 b0_first=f800 b1_csum_before=1b8c0000 b1_csum_after=1b8c0000
SHOW_B0
REJECT index2=0 index9=0 draw=0x48000a40 equals_b0=1
PROBE_DONE
```

- `b0_csum` 在切到 buffer 1 后不变，`b1_first=07e0` 且 `b1_csum` 改变：M5GFX 的 `fillScreen()` 写进了 buffer 1。
- 切回 buffer 0 后 `b0_first=f800`，`b1_csum` 不变：写回 buffer 0，没有串写。
- 越界索引返回 false，绘制目标保持不变。

## 截帧

纯 Python PNG 解码，逐像素统计（详见 `evidence/frame-colors.txt`）：

| 帧 | SHA256 | 结果 |
| --- | --- | --- |
| `frame_show_b1.png` | `6c21664be07a8cb2c54e11aab3478dd9ee12753b26e474424c22040eb100eabd` | 100% `(0,255,0)` |
| `frame_show_b0.png` | `515463f8923de28303aebb8b26d9e385d5fcaec7003b29c83e0d1877b9e8d680` | 100% `(255,0,0)` |

## 结论

- 一个 `setDrawBuffer(index)` 形式的公开接口，在 Tab5 路径上确实能让 M5GFX 的绘制目标跟随所选物理缓冲，
  翻页时把该缓冲交给 `esp_lcd_panel_draw_bitmap()` 即可上屏。作者的第三段本地代码可以由它替代。
- 实现要点与之前回复一致：行表整体重建、只在写事务之外切换、用实际分配数而不是请求数做索引校验。
- 该接口在 `develop` `9505373` 中不存在，是否加入、命名和板级范围由维护者决定。

## 未覆盖 / 风险

- 实机 Tab5：`NOT RUN`。作者的实机翻页数据（317 次 / 18.3 ms）未复现。
- 翻页节奏、撕裂、帧率、带宽：未测量。
- 三缓冲路径、显示旋转、写事务中途切换：未执行。
- `Panel_LT8912B`、IDF 6.x 运行时、CoreP4X / StamP4XHub：`NOT RUN`。
- 原型只验证单线程、事务外的顺序切换；并发与自动 display 的交互未做压力测试。
