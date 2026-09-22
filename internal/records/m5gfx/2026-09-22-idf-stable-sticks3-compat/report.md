# M5GFX × ESP-IDF 稳定版在 ESP32-S3（StickS3）上的兼容性验证报告

## 1. 任务背景与目标

用户要求验证：在 **StickS3**（ESP32-S3）上，**最新稳定版 ESP-IDF** 与 **M5GFX** 一起使用
是否存在兼容问题。

- 目标：在 `esp32s3` 目标上，把 M5GFX 作为 ESP-IDF 组件编译并链接进一个真实调用其 API 的应用；
- 对照：同一工程换用不同 IDF 稳定版、以及固件正在使用的 M5GFX 版本；
- 验收层级：`build`（编译 + 链接）。

## 2. 环境与版本

| 项 | 值 |
| --- | --- |
| 宿主 | Apple Silicon macOS |
| 编译器容器 | 官方 `espressif/idf` 镜像，`linux/arm64` 原生（未用模拟） |
| 目标 | `esp32s3`（StickS3 的芯片） |
| 被测库 | M5GFX `0.2.30`（最新发布 tag）；对照 `0.2.28`（固件在用版本） |
| IDF | `v6.0.2`（最新稳定）、`v5.5.5`（5.x 最新稳定）、`v5.4.4`（LTS） |

## 3. 方法

1. 取 M5GFX `0.2.30` 源码，整棵放到最小工程的 `components/M5GFX`；
2. `main/main.cpp` 采用 M5GFX 自带的 `examples/Test/build_test`：实例化 `M5GFX` 与 `M5Canvas`，
   调用绘制、画布、`pushSprite/pushRotateZoom`、`drawPng/Jpg/Bmp/Qoi` 等大量 API，
   并调用 `display.init()`（运行期做板卡自动识别，StickS3 在识别表内）；
3. 用内部容器调度器按精确镜像标签构建，逐次读取 JSONL `result`（状态、镜像大小、SHA-256）；
4. 单独提取每个构建的编译告警，排除容器自身的 `getpwuid` / git 归属提示。

## 4. 结果

| 场景 | 状态 | 耗时 | 应用镜像 | SHA-256（前 16） | 编译告警 |
| --- | --- | --- | --- | --- | --- |
| M5GFX 0.2.30 / IDF v6.0.2 | succeeded | 61.2 s | 368,960 B | `eb4180f2a879d839` | 0 |
| M5GFX 0.2.30 / IDF v5.5.5 | succeeded | 66.2 s | 367,152 B | `9babae2e9e9ac55a` | 0 |
| M5GFX 0.2.30 / IDF v5.4.4 | succeeded | 54.3 s | 381,728 B | `836abd6807bd5367` | 0 |
| M5GFX 0.2.28 / IDF v6.0.2 | succeeded | 55.4 s | 368,016 B | `3c41a06de7b45c1f` | 1（无害） |

- 0.2.28 在 v6.0.2 上的告警：`src/lgfx/v1/platforms/esp32/common.cpp:293` 的
  `get_rc_fast_frequency` “set but not used”，另有 IDF 的 legacy I2C 弃用提示
  （`CONFIG_I2C_SUPPRESS_DEPRECATE_WARN`）。都不影响构建或链接结果。
- 0.2.30 应用镜像比 0.2.28 大 944 B，说明 0.2.30 走的的确是同一套 ESP32-S3 平台代码路径。

### 4.1 静态佐证：M5GFX 显式支持 IDF 6

M5GFX 0.2.30 源码里有 **62 处 `ESP_IDF_VERSION` 分支**，其中与 ESP32-S3 直接相关的都带有
`>= ESP_IDF_VERSION_VAL(6, 0, 0)` 分支：

- `lgfx/v1/platforms/esp32/Bus_SPI.inl:456` —— SPI 面板总线（DMA/时钟配置）；
- `lgfx/v1/platforms/esp32/Light_PWM.inl:101` —— LEDC 背光，IDF 6 走新分支；
- `lgfx/v1/platforms/esp32/common.inl:60` —— I2C 复位寄存器（`i2c_ll_reset_register` 在 IDF 6 的差异）；
- `lgfx/v1/platforms/esp32/common.inl:1560/1572`、`common.hpp:101` —— GPIO/外设配置差异。

即：这不是“恰好能编过”，而是库方按 IDF 6 做了适配。

## 5. 结论

在**构建/链接层**，StickS3（`esp32s3`）上“最新稳定版 IDF（v6.0.2）+ M5GFX（0.2.30）”**没有兼容问题**：
编译零告警、链接通过，并且固件在用的 M5GFX 0.2.28 同样能在 v6.0.2 上构建。

**但这不等于运行期没有问题**——见下节。

## 6. 未覆盖项、风险与回滚

| 未覆盖 | 原因 |
| --- | --- |
| 实机运行（显示点亮、板卡自动识别命中 StickS3、运行期稳定性） | 本轮**未烧录**任何设备；结论只到构建层 |
| M5Unified + M5GFX 组合、Arduino-as-component 组合 | 本轮只测 M5GFX 单组件 |
| IDF 6.1+ / 其他芯片 | 未测 |

风险与回滚：本轮**没有**对任何设备做状态变更（未烧录、未复位、未占槽）；测试工程与构建产物都在
临时工作目录，可随时删除。
