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

**实机运行层（第二节追加）同样通过**，详见第 7 节。

## 6. 未覆盖项、风险与回滚

| 未覆盖 | 原因 |
| --- | --- |
| 屏幕显示**内容**的精确判读 | 治具相机对高亮小屏过曝，只能确认“已点亮并被驱动” |
| M5Unified + M5GFX 组合、Arduino-as-component 组合 | 只测了 M5GFX 单组件 |
| IDF 6.1+ / 其他芯片 | 未测 |

风险与回滚：实机测试使用内部硬件中台的 Lease 机制，测试结束后已把**测试前固件原样刷回**
（`fw-00498fd00ff84da1`，含原有 NVS），节点恢复 idle/可分配并释放 Lease（见第 7 节）。


## 7. 实机运行验证（追加轮）

用户确认后，在实体 **StickS3** 测试槽上把 v6.0.2 的产物烧进去做了运行验证，分两个场景，最后回刷原固件。

### 7.1 场景一：上游 `examples/Test/build_test`

- 产物：`fw-86a7050720fe4e1c`（434,496 B，sha256 `5000f77e…f3940`），地址 0，`reboot=true`
- 任务 `task-6033fc02929a4503`：`passed`（`monitor_close` → `flash` → `monitor_open` 全部 done）
- 串口断言命中：`I (346) M5GFX: [Autodetect] board_M5StickS3`
  —— **板卡自动识别在 IDF 6.0.2 下正确命中 StickS3**，这条路径要先经 I2C 读 M5PM1 设备寄存器
  （正是本报告 4.1 列出的 IDF 6 分支之一），随后才点亮面板。
- 该示例 `setup()` 会长时间阻塞 CPU1（361 次 `pushRotateZoom` 等），触发 **1 次 task watchdog** 告警；
  这是示例自身的阻塞式负载，不是库/IDF 组合的问题——场景二用带 `vTaskDelay` 的最小程序交叉验证。

### 7.2 场景二：最小程序（init → draw → 空闲喂狗）

- 产物：`fw-24a336a20c494fba`（390,672 B，sha256 `2b264532…73f5`）
- 任务 `task-afb17ff19d3f4c98`：`passed`，断言 `M5GFX_DRAW_DONE` 命中
- 串口：

```text
I (678)  m5gfx-check: M5GFX_INIT_OK=1 W=135 H=240
I (698)  m5gfx-check: M5GFX_DRAW_DONE
I (698)  m5gfx-check: M5GFX_TICK=0
...
I (37698) m5gfx-check: M5GFX_TICK=37
```

  - `M5GFX_INIT_OK=1` → `display.init()` 返回成功；
  - `W=135 H=240` → 面板几何与 StickS3 LCD 一致，说明选中了 StickS3 板型；
  - 连续 38 s / 38 次 tick，**0** 条 watchdog / panic / abort。

### 7.3 相机证据

两帧（`evidence/runtime-camera-1-build-example.jpg`、`runtime-camera-2-minimal.jpg`）都能看到
StickS3 的 LCD **点亮并有内容**，但治具相机对该小尺寸高亮屏严重过曝，**读不出具体画面**，
因此“显示内容正确”记为 `PARTIAL`，几何与行为结论以串口为准。

### 7.4 恢复现场

测试完成后按内部中台流程把**测试前固件原样刷回**：

- 回刷产物 `fw-00498fd00ff84da1`（`uiflow2-sticks3-v2.5.3-fix3-38312aea.bin`，8,384,512 B，
  sha256 `770f0b1c…`），与测试前设备上的镜像**逐字节一致**；
- 任务 `task-fa81d1a7fc9b4e57`：`passed`，断言 `WiFi initialized` 命中（UIFlow2 V2.5.3 横幅 + 网络初始化）；
- 该镜像自带原有 NVS 数据，因此固件与 NVS 一起回到测试前状态；
- 节点回到 idle / allocatable / 无当前任务，Lease 已释放。

### 7.5 结论（运行层）

StickS3 上 **M5GFX 0.2.30 + ESP-IDF v6.0.2 运行正常**：板卡自动识别命中 StickS3、面板初始化成功、
几何正确、绘制命令执行完成、连续运行无看门狗/崩溃。构建层与运行层均无兼容性问题。
