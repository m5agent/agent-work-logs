# m5stack/esphome-yaml #128 — display noise on 2026.11 and PR #7 workaround

## 1. 问题来源

- issue：m5stack/esphome-yaml#128 "Voice Pyramid example fails to compile with ESPHome
  2026.11.1 but compiles successfully with 2026.10.2"
  https://github.com/m5stack/esphome-yaml/issues/128
- 新评论（2026-12-03T21:47:29Z，作者 logical-and）：
  https://github.com/m5stack/esphome-yaml/issues/128#issuecomment-7393302514
  - 修复在 m5stack/esphome#7。
  - 除灯效编译失败外，2026.11 还有第二个问题：`m5_atoms3_voice_ui` 能编译，但
    AtomS3R 屏幕只有随机噪声。
  - PR 同时修复两处，且仍可在 2026.10.x 构建。
  - 合并前可加 `external_components`，使用
    `github://logical-and/esphome@fix/voice-pyramid-esphome-2026.11` 的
    `m5_voice_pyramid_kit` 与 `m5_atoms3_voice_ui`。

此前 m5agent 已在 issue 中回复过灯效编译根因（2026-11-26），并在 PR #7 复核过两处改动
（2026-12-03）：
https://github.com/m5stack/esphome/pull/7#issuecomment-7393743889

## 2. 结论

新评论的显示问题成立，PR #7 的显示修复方向正确。该问题不是渲染算法错误，而是 2026.11
显示绘制 API 变更后旧重载不再到达驱动的块拷贝：

1. `M5Atoms3VoiceUI::flush_()` 原先调用
   `draw_pixels_at(..., display::COLOR_ORDER_RGB, ...)`（PR 前版本）。
2. 2026.11 的 `Display::draw_pixels_internal()` 为兼容旧驱动，会反向调用带 `ColorOrder`
   的 `draw_pixels_at()`；基类实现按像素调用 `draw_pixel_at()`。
3. `MipiSpiBuffer::draw_pixel_at()` 只写自己的 `buffer_`，不发送；
   `MipiSpiBuffer` 只在 `draw_pixels_internal()` 的块路径发送。
4. Voice UI 的显示配置是 `update_interval: never`，没有周期刷新把 `buffer_` 推出去，
   所以面板不更新，保持未初始化内容（作者看到的噪声）。
5. PR #7 在 `#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 11, 0)` 下改用不带
   `ColorOrder` 的 `draw_pixels_at()`，直接进入 `draw_pixels_internal()`，
   `mipi_spi` 的块拷贝重新生效；2026.10.x 保留旧调用。

同一 PR 的灯效修复（`CorrectedBufferColorAccessor` + `{2, 1, 0}` + 版本门控）已在
PR #7 复核中确认，不再重复。

## 3. 代码路径

PR head：`logical-and/esphome@66e1e90c00917b0ae1ff6ae73e4f1f91907b2f90`

- 显示修复：`esphome/components/m5_atoms3_voice_ui/m5_atoms3_voice_ui.cpp:179-186`
  - 2026.11 分支：`draw_pixels_at(x1, y1, width, height, data, COLOR_BITNESS_565, big_endian_)`
  - 2026.10 分支：保留 `COLOR_ORDER_RGB` 参数。
- 灯效修复：`esphome/components/m5_voice_pyramid_kit/light/m5_voice_pyramid_light.h:30-34`
  与 `.cpp:29-33`。
- 2026.11 基类行为：ESPHome 2026.11.2 的
  `esphome/components/display/display.cpp:129-146` 中，带 `ColorOrder` 的旧重载按像素
  绘制；`display.h:822-834` 要求驱动改为覆盖 `draw_pixels_internal()`。

## 4. workaround 源优先级

评论中的 snippet 把 fork 源放在用户主配置的 `external_components` 中，而示例包
`common/atoms3r-voice-pyramid-satellite.yaml:145-155` 也声明了
`m5stack/esphome@feat-voice-pyramid`。需要确认前者不会被后者覆盖。

本地用两个 local 源做顺序测试：

- 包源 A、主配置源 B，`esphome config` 输出顺序为 A 然后 B；
- `esphome/components/external_components/__init__.py` 按配置顺序逐个调用
  `loader.install_meta_finder()`，后者执行 `sys.meta_path.insert(0, ...)`；
- 因此后处理的主配置源 B 优先，snippet 确实覆盖包源。

证据：`evidence/external-components-order.txt`。

## 5. 构建证据（沿用 PR #7 复核）

2026-12-03 的 PR #7 复核中，用两组件 + `atoms3r-lcd-st7735` 设置的最小配置构建：

| ESPHome | 结果 |
| --- | --- |
| 2026.11.2 | PASS |
| 2026.10.2 | PASS |

本轮没有重复构建；上游 PR head 未变化（仍为 `66e1e90`）。构建细节和版本门控结论见
PR #7 复核评论。

## 6. 虚拟设备执行（2026-12-04）

- 设备：`atoms3r`，runtime `esp32sim`，variant `st7735s`，128×128。
- 固件：`cf33f9991f7ba4919cde6dd804ef09775a1a7bec3f2b83ec587f12fab9e44dbd`
  （2026.11.2，`vp-factory-2026.11.2-flash.bin`）。
- 会话：`79958a079ea4444fa1738c65eea80a6b`，2026-12-03T22:17:54Z 创建，已停止并保留历史。
- runtime identity：commit `4b3dc9c5e5a58aaf4da354691ab2483014392db4`，
  binary SHA256 `8dfcee61f414cfdf72caea15ebbbc4d744e662d8da9cb577bdd40665384f37ae`，
  ROM SHA256 `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。
- 串口：`setup()` finished successfully；`timer: init timer manager: fps=30 period=33 ms`。
- panel `frames`：

```text
2026-12-03T22:17:58Z frames=1328
2026-12-03T22:18:00Z frames=2382
2026-12-03T22:18:02Z frames=3408
2026-12-03T22:18:04Z frames=4448
2026-12-03T22:18:06Z frames=5472
2026-12-03T22:18:08Z frames=6512
```

- 解释：`frames` 单调增长，说明块路径持续向面板提交帧。该计数不能证明像素内容正确；
  `frame.png` 仍为 125 B 纯黑（SHA256 `76591007...`），动画未视觉确认。
- 会话已 `DELETE` 停止，未 purge，历史保留。

## 7. 回复要点（英文）

- 结论：确认第二个失败是显示路径的 2026.11 兼容问题；PR #7 修复正确，无变更请求。
- 证据等级：virtual-device validation（启动 + 面板写路径）+ code-level verification；
  构建沿用 PR #7 复核。
- 步骤：合并前用评论中的 snippet；分支 head 与 PR 一致，可 pin `@66e1e90`；
  合并后移除 override。`esphome-yaml` 无需改动。
- 未覆盖：动画视觉、LED/音频/触摸、真机、完整 factory（audio stack）在 2026.10.2 的重建；
  旧/新代码运行时 A/B 未执行。

## 8. 未覆盖与风险

- 本次仅验证帧被推到面板，未验证帧内容；模拟器 `frame.png` 纯黑。
- 物理 AtomS3R + Voice Pyramid 未测；作者报告真机动画正常。
- 完整 factory YAML 的 2026.10.2 路径未在本轮重建；灯效与显示两个组件分别受版本门控。
- workaround 是 fork 分支，长期应回到合并后的 `m5stack/esphome` 源；分支移动会使复现漂移。
