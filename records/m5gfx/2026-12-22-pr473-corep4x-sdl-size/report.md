# M5GFX #473 SDL：M5CoreP4X 面板尺寸修正复核报告

## 背景

- 来源：https://github.com/m5stack/M5GFX/pull/473，作者 `ainyan03`，英文标题
  *SDL: set M5CoreP4X panel size to 480x480*，OPEN，0 条评论、0 条 review。
- PR base：`33fecf64ebaf1fbc3887e162f3626acbdb15e335`；head：
  `ed3fb5d4b917f04d3c9bf1945011f79298771430`，仅修改 `src/M5GFX.cpp`（+5/-0）。
- 现象：主机 SDL 构建中，`board_M5CoreP4X` 在窗口标题 switch 中有 `"M5CoreP4X"`，
  但 panel 尺寸 switch 没有对应分支，落到函数开头的默认 `w=320, h=240`。

## 结论

- 状态：`PARTIAL`（host-level SDL test + code-level verification PASS；hardware/virtual-device NOT RUN）。
- 根因与修复：在 SDL `init_impl()` 的 panel 尺寸 switch 新增
  `case board_M5CoreP4X: w = 480; h = 480; break;`，与板级规格一致。
- 影响面：仅影响主机 SDL 构建的 `M5GFX::init_impl()` 面板初始化；未改 ESP 平台固件路径、
  其他板卡分支或公共 API。触摸配置由现有代码按 `w-1`/`h-1` 生成，即 `0..479`。
- 未发现阻塞问题；PR 为最小且正确的修复。

## 证据

### 代码或配置

```cpp
// src/M5GFX.cpp:1289-1293（PR head）
    case board_M5CoreP4X:
      w = 480;
      h = 480;
      break;
```

```cpp
// src/M5GFX.cpp:1333-1338（PR head）
      auto cfg = t->config();
      cfg.x_min = 0;
      cfg.x_max = w - 1;
      cfg.y_min = 0;
      cfg.y_max = h - 1;
      cfg.bus_shared = false;
```

板级规格 `extras/board_spec/boards/m5stack_corep4x.json`：display width/height 为 480/480，
touch `x_max/y_max` 为 479/479。

### 执行

- 环境：macOS 26.5.1 arm64；Apple clang 21.0.0；SDL 2.32.72。
- 构建：在 PR head 源码树上按仓库 `CMakeLists.txt` 的源文件集合以 clang/clang++ 编译
  `test_sdl_corep4x.cpp`，定义 `M5GFX_BOARD=board_M5CoreP4X`，链接 SDL2。
- 运行：`SDL_VIDEODRIVER=dummy` 下执行最小程序，仅调用 `M5GFX::init()` 并输出尺寸。

| 版本 | 输出 | 退出码 |
| --- | --- | --- |
| PR head | `init=1 width=480 height=480` | 0 |
| base `src/M5GFX.cpp`（同一 harness/对象） | `init=1 width=320 height=240` | 1（断言 480x480 失败） |

Device Service 当前 45 个 profile 中含 `corep4x`（display 480x480，esp32sim，peripheral_status=partial）；
但该虚拟设备执行 ESP_PLATFORM 固件路径，不编译 `#else` 下的主机 SDL `M5GFX::init_impl()`，
因此本次以 host-level SDL 构建/运行直接验证改动路径。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | PR head SDL host 构建成功并链接 |
| transport | NOT RUN | 本改动不涉及 |
| device_response | NOT RUN | 本改动不涉及 |
| data_behavior | PASS | host 程序读取 `width()/height()` 为 480/480；base 为 320/240 |
| visual_or_physical | NOT RUN | 未做 SDL 窗口可视化/实机显示与触摸验证 |

## 验证边界

- 未在真实 M5CoreP4X 硬件或 SDL 图形窗口上做人工视觉与鼠标触摸验证；无 SDL 实机场景。
- 虚拟设备 `corep4x` profile 不执行主机 SDL 分支；ESP 平台面板驱动未被本 PR 修改。
- 窗口标题/尺寸、触摸范围映射仅代码级确认；运行时 `width()/height()` 已由 host 测试确认。

## 风险与回滚

- 无不可逆操作，未 push 上游、未修改仓库、未关闭 PR。
- 回滚：移除 `src/M5GFX.cpp` 中 `case board_M5CoreP4X` 的 5 行即可恢复原默认 320x240 行为。
