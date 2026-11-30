# M5GFX #456 follow-up report

## 背景

- 2026-11-30，`m5stack/M5GFX#457`（author ainyan03）把「应用可请求 1..3 块 DPI 帧缓冲」合并进
  `develop`（merge commit `95053731739d1bd5181a4bf98dda447b36293318`）。
- 作者在 issue #456 追加评论，给出用法：

  ```cpp
  M5.Display.setBufferCount(2);   // before M5.begin()
  M5.begin();
  auto panel = static_cast<lgfx::Panel_DSI*>(M5.Display.getPanel());
  void* fb1 = panel->getBuffer(1);
  esp_lcd_panel_handle_t handle = panel->getPanelHandle();
  ```

  并说明 M5GFX 仍只画 buffer 0，询问能否借此丢掉 #456 里的本地构建补丁。
- 由于 #457 已在 PR 阶段由 m5agent 做过虚拟设备验证（记录
  `records/m5gfx/2026-11-30-pr457-dsi-framebuffers/`），本次只回答**新增问题**：
  `develop` 上这段代码是否按作者描述工作，以及它替代了本地补丁的哪些部分。

## 本地补丁包含的三件事

来自 #456 正文：

1. 把 `Panel_DSI::init_dpi()` 的 `num_fbs` 从 1 改回 2（构建补丁）。
2. 通过派生结构体读取 protected 的 `_disp_panel_handle` / `_lines_buffer`，拿到第二块缓冲
   和 `esp_lcd` handle。
3. 在 M5GFX 应绘制到另一块缓冲时重新指向行表（`_lines_buffer`）。

`develop` 的 #457 覆盖第 1、2 件；第 3 件不在该改动范围内。

## 本次核查

### 代码

- `src/lgfx/v1/panel/Panel_FrameBufferBase.hpp:69-75`：新增 `getBuffer()`（绘制目标，
  默认转发 `getBuffer(0)`）、`getBuffer(index)`、`getBufferCount()`；`_lines_buffer`
  仍在 `protected` 区（`:74` 之后）。
- `src/lgfx/v1/platforms/esp32p4/Panel_DSI.hpp:55`：`config_detail_t::fb_num = 1`；
  `:65-76`：`getBuffer(index)`、按非空指针计数的 `getBufferCount()`、`getPanelHandle()`
  （未 init 时为 `nullptr`）。
- `src/lgfx/v1/platforms/esp32p4/Panel_DSI.inl:97`：`dpi_config.num_fbs = _config_detail.fb_num`；
  `:146` 钳制 1..3；`:156-171` 按 1/2/3 取缓冲。
- `src/M5GFX.cpp:1068`：自动识别路径在 `init()` 前把 `_buffer_count` 写进面板的 `fb_num`。
- 全树 `grep -n "setDrawBuffer\|setFrameBuffer" src` 无结果 → 没有公开的绘制目标切换接口；
  `Panel_FrameBufferBase::_lines_buffer` 仍只能由派生类访问。

### 构建

工作区 `/tmp/pr457dev`，`libs/M5GFX` = `develop` `9505373` 源码副本，`libs/M5Unified` =
0.3.1（`fb20bf9`）。编译依赖文件确认 `M5GFX.cpp` 解析到 `/tmp/pr457dev/libs/M5GFX/src/M5GFX.cpp`。

```bash
arduino-cli compile --fqbn esp32:esp32:m5stack_tab5 --libraries ./libs \
  --build-path probe_dev/build probe_dev

# flash_args:
#   --flash-mode dio --flash-freq 80m --flash-size 16MB
#   0x2000  probe_dev.ino.bootloader.bin
#   0x8000  probe_dev.ino.partitions.bin
#   0xe000  boot_app0.bin
#   0x10000 probe_dev.ino.bin
esptool --chip esp32p4 merge-bin -o probe_dev.merged.bin --flash-mode dio \
  --flash-freq 80m --flash-size 16MB --pad-to-size 16MB \
  0x2000 probe_dev.ino.bootloader.bin 0x8000 probe_dev.ino.partitions.bin \
  0xe000 boot_app0.bin 0x10000 probe_dev.ino.bin
```

- merged BIN SHA256：`0d75f096e3c55462201e680b9eaf7c18b03ed594b48154bc919e96168430872e`，16,777,216 B。
- sketch：`code/probe_dev.ino`（只用公开 API：`setBufferCount`、`M5.begin()`、
  `getBuffer(0/1)`、`getPanelHandle()`）。

### 运行

本机 Device Service `8787` 的 `tab5` profile，`esp32sim`，`m5stack-tab5`，720x1280，
32 MiB PSRAM，16 MiB flash。session `3e3e2ba6c4374045910f2828e66013e2`，
runtime commit `95c38ee42a52d3523b1e11aae1b9506383a16d39`，
binary `06c3d9c9743dc64a92bc81cfa4af4c2baff017d09124250a1051a1854ca280b8`。

串口（`evidence/serial.txt`）：

```
BEGIN board=22 requested=2 free_before=33551856 free_after=29864676 delta=3687180
PANEL native=720x1280 logical=720x1280 allocated=2 b0=0x48000a40 b1=0x481c2a80 b2=0x0 handle=0x4ff3e520
DRAWTARGET buffer=0x48000a40 equals_b0=1
MFX_DRAW target=0x48000a40 b0_first=001f b1_first=0000 b1_csum_before=00000000 b1_csum_after=00000000
SHOW_B1 handle=0x4ff3e520 b1=0x481c2a80 b1_csum=7ed5ec00
SHOW_B0 b0=0x48000a40 b0_csum=da686000 b1_csum=7ed5ec00 pixels=921600
PROBE_DONE
```

- `board=22` 是自动识别出的 M5Tab5；`requested=2`、`allocated=2`，说明 `M5.begin()` 路径
  接受 `setBufferCount(2)`。
- `b1-b0 = 1,843,264 B`，与 720x1280 RGB565 的一块缓冲一致；PSRAM 使用 3,687,180 B，
  与 PR 阶段两块缓冲的实测一致。
- `fillScreen(0x001F)` 之后 buffer 0 首像素 `0x001f`，buffer 1 仍全 0（`b1_csum` 不变），
  `getBuffer()` 始终等于 `b0` → M5GFX 绘制目标没有切到第二块。

截帧（`evidence/frame-colors.txt`，纯 Python PNG 解码）：

- `frame_show_b1.png`（`0525ce42…`）：720x1280，四象限分别为红/绿/蓝/白，即 buffer 1
  的内容被 `esp_lcd_panel_draw_bitmap()` 上屏。
- `frame_show_b0.png`（`1ac6b8dc…`）：全品红，即 M5GFX 画进 buffer 0 后翻到 buffer 0。
- `frame_probe_done.png`：与 `frame_show_b0.png` 相同。

## 结论与影响

- `develop` 的公开 API 覆盖了本地补丁的「申请两块」与「拿到缓冲地址 / esp_lcd handle」，
  这部分补丁可以删除。
- 没有覆盖「让 M5GFX 画到另一块」：`_lines_buffer` 仍 protected，且 `getBuffer()` 恒定
  返回 buffer 0。翻页循环若需要 M5GFX 的输出落在后台缓冲，仍需保留派生结构体重绑行表
  的代码；若应用自己把 `M5Canvas` 拷进 `getBuffer(1)`，则不再需要。
- 这也回答了作者「能否丢掉本地补丁」：取决于补丁是否只做了前两件事。

## 未覆盖 / 风险

- 实机 Tab5：`NOT RUN`，本机无实机。
- 绘制目标切换（`setDrawBuffer` 类接口）：`develop` 不存在，未执行；若后续加入，之前评审
  记录中的两点仍适用：行表必须整体重建，且只能在写事务之外切换。
- `Panel_LT8912B` 路径、IDF 6.x 运行时、CoreP4X / StamP4XHub：`NOT RUN`。
- 翻页节奏、撕裂、带宽：未测量；本次只验证单帧切换与绘制目标归属。
