# M5GFX PR #473：M5CoreP4X SDL 面板尺寸修正复核

- 日期：`2026-12-22`
- 结果：`PARTIAL`（host-level SDL test + code-level verification 通过；hardware 与 virtual-device validation NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/473（作者 `ainyan03`，英文，OPEN，0 条评论）
- 源码版本：PR head `m5stack/M5GFX @ ed3fb5d4b917f04d3c9bf1945011f79298771430`，base `33fecf64ebaf1fbc3887e162f3626acbdb15e335`
- 环境：macOS 26.5.1 arm64；Apple clang 21.0.0；SDL 2.32.72；Node v26.14.0

## 结论

改动与描述一致，未发现阻塞问题：

1. `src/M5GFX.cpp` 的 SDL `init_impl()` 在 panel 尺寸 switch 中为 `board_M5CoreP4X` 新增 `w = 480`、`h = 480`；此前该板只有窗口标题分支，尺寸落到默认 `320x240`。
2. 板级规格 `extras/board_spec/boards/m5stack_corep4x.json` 为 display `480x480`、touch `x_max/y_max = 479`；新增分支与规格一致，SDL 触摸范围自动由 `w-1`/`h-1` 得到 `0..479`。
3. 在 macOS SDL host 构建上以 `M5GFX_BOARD=board_M5CoreP4X` 编译运行最小程序：PR head 输出 `width=480 height=480`（exit 0）；同一 harness 用 base `M5GFX.cpp` 输出 `width=320 height=240`（exit 1），确认修复前后的差异。
4. 作者所述 macOS SDL 验证与本次 host 复测一致；本机未做硬件验证。

## 关键证据

- `evidence/pr473.diff`：PR 差异，仅 `src/M5GFX.cpp` +5。
- `evidence/base-sdl-test.txt` / `evidence/head-sdl-test.txt`：SDL host 构建在 base 与 head 的尺寸输出对照。
- `evidence/source-excerpts.txt`：PR head 代码位置与 `m5stack_corep4x.json` 规格。
- `evidence/device-profiles.txt`：Device Service 当前 45 个 profile 含 `corep4x`（480x480，esp32sim）；该 profile 不编译主机 SDL 路径。
- `evidence/environment.txt`：复测环境。
- `code/test_sdl_corep4x.cpp`：最小 host 复现程序。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR diff、环境、设备目录、源码摘录、base/head host 测试输出
- `code/`：host 复现测试源码

## 未覆盖项

- 真实 M5CoreP4X 硬件上的 SDL 窗口与触摸：`NOT RUN`（无 SDL 实机场景，本修复仅主机 SDL 后端）。
- 虚拟设备验证：`NOT RUN`（`corep4x` esp32sim profile 存在并可运行，但走 ESP_PLATFORM 固件路径，不执行 `#else` 的主机 SDL `init_impl()`；因此用 host-level SDL 测试直接验证本改动路径）。
- 实机面板/触摸硬件行为：`NOT RUN`；本 PR 未改实机 `Panel_CO5300` 等驱动路径。
