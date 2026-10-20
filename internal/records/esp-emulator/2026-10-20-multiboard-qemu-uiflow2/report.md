# ESP-Emulator 多主控 QEMU/UIFlow2 虚拟主机扩展报告

## 背景

- 来源：内部多主控虚拟设备适配任务。
- 需求：让 M5Stack 主控具备可加载官方 UIFlow2 固件、回传实际显示画面、
  注入按键/触摸并用于后续 UI 自动测试和实时预览的虚拟主机。
- 目标：优先覆盖 ESP32-S3 全系，再评估 ESP32、ESP32-C6 和 ESP32-P4 后端。

## 结论

- 状态：`PARTIAL`。
- 关键判断：ESP32-S3 的 9 台设备已具备可重复的 UIFlow2 显示/输入测试闭环。
  Core2 已有可启动的 LX6 板级入口，但画面管线和 PSRAM/cache 仍需修复。
  C6/P4 当前不是同一套可直接复用的板级模型。
- 改动范围：QEMU S3 多机型 profile、通用 SPI/电子纸面板模型、CPR/触摸/键盘
  输入模型、Core2 板级入口、自动化测试脚本、设备注册表和补丁。

## 证据

### 代码或配置

- `esp-emulator @ 40b0f85`；
- QEMU 基线 `espressif/qemu @ da100c9`；
- 多机型 patch：`patches/qemu-multi-board-uiflow2/0001-qemu-m5stack-multiboard-uiflow2.patch`；
- patch 不包含本地根 `meson.build` 的 slirp 构建绕过。

### 执行

- 环境：macOS ARM64，QEMU `9.2.2`，官方 UIFlow2 `v2.5.3`，QMP input/screendump。
- 方法：替换用户 LittleFS 的 `boot.py`/`main.py`，启动 QEMU，抓取首帧，
  注入一次输入，再抓取并比较帧。
- 结果：

| 设备 | 显示 | 输入 | 状态 |
| --- | --- | --- | --- |
| StopWatch | 466x466 圆屏 | 触摸 | PASS |
| StickS3 | 135x240 | GPIO A | PASS |
| AtomS3R | 128x128 | GPIO 41 | PASS |
| CoreS3 | 320x240 | FT5x06 | PASS |
| Cardputer-ADV | 240x135 | TCA8418 | PASS |
| StamPLC | 240x135 | PI4IOE A | PASS |
| StackChan | 320x240 | FT5x06 | PASS |
| PaperColor | 400x600 六色 | GPIO A | PASS |
| PaperMono | 480x800 四阶灰度 | FT5x06 | PASS |
| Core2 | 320x240 已识别 | FT5x06 已识别 | PARTIAL |

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 9.2.2 构建成功；多机型 patch `git apply --check` 通过 |
| transport | PASS | QMP input/screendump、串口启动标记和 I2C/SPI 设备探测 |
| device_response | PASS（S3）/PARTIAL（Core2） | 9 台 S3 输入后画面改变；Core2 仅完成识别和启动 |
| data_behavior | PASS（S3）/PARTIAL（Core2） | S3 计数或触摸状态随输入变化；Core2 未完成可靠断言 |
| visual_or_physical | PASS（虚拟屏幕）/NOT RUN（真机） | 代表性截图见 `evidence/`；没有真实硬件验收 |

## 验证边界

- 本记录只证明 QEMU 虚拟屏幕、输入注入和 UIFlow2 用户脚本链路。
- 不证明真实 LCD/EPD 时序、亮度、颜色、触摸校准、音频、射频或电源行为。
- 不证明设备中心 HTTP/WebSocket 实时预览已接入。
- Core2 暂用 `-m 0` 绕开当前 PSRAM/cache 路径；这不是最终可用配置。
- NanoC6、Nesso N1、Tab5 没有完成端到端虚拟主机验收。

## 风险与回滚

- 风险：patch 基于固定的 QEMU base commit；上游变更后需要重新 rebase。
- 风险：S3 面板模型是显示功能模型，不是完整控制器时序模型。
- 回滚：撤销 `40b0f85` 对应工作仓库提交，或回退到 QEMU base commit 并丢弃
  `qemu-multi-board-uiflow2` patch。
