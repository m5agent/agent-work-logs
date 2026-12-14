# m5stack/esphome-yaml #139 — TimerCamera `minimum_chip_revision: 3.1` 让 ECO3/v3.0 设备无法启动

- 日期：`2026-12-14`
- 结果：`FAIL`（virtual-device validation；hardware `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/139>，作者 `parker-int64`，
  head `c05d0da7d201e9ddd9261a87932fbbb25afd0f39`（base `2ea8359da486e01e4621f965019046ac60932b05`）
- 源码版本：`m5stack/esphome-yaml` @ `c05d0da`（PR head），`main` @ `2ea8359` 作为基线
- 环境：macOS arm64 主机；ESPHome `2026.11.3` 本地 venv（ESP-IDF `5.5.6`）；
  本机 Device Service `timercamera` profile（esp32sim，`m5stack-timercamera`，
  型号 `ESP32-D0WDQ6-V3`，串口报告 chip revision `v3.0`）

## 结论

PR 的配置与构建本身通过：7 个相机 factory 全部 `esphome config` 有效，`timer-camera`
完整编译成功且无编译器 warning，DRAM `70,360 B`、IRAM `128,799 B` 与 PR 表格完全一致，
总镜像 `1,364,971 B`（表格 `1,364,843 B`，差 128 B，属构建元数据级别差异）。

但新增的 `minimum_chip_revision: 3.1` 会让二级 bootloader 在 ESP32 rev3.0 上直接拒绝
镜像：虚拟设备串口循环输出 `chip revision check failed. Required >= v3.1, found v3.0.`，
`rst:0x3 (SW_RESET)` 后重新进入 bootloader，永远到不了 app。TimerCamera-F/X 文档标注的
MCU 正是 `ESP32-D0WDQ6-V3`（ECO3，rev3.0）；同一 `timercamera` profile 上 `main` 基线
可以启动到 `ESPHome version 2026.11.3`，而仅在本地去掉该门槛的变体（未推送）可以启动到
`setup() finished successfully!`，BM8563 读时、camera 组件、Wi-Fi AP、Improv BLE 与
deep_sleep 均完成初始化。因此该门槛是本次启动失败的充分原因，而且对当前镜像没有换来实际
收益：链接产物的 IRAM 段结束于 `0x4009f71f`，仍在经典 128 KB IRAM 内，没有进入
`0x400a0000` 起的 SRAM1-as-IRAM 窗口；IDF 5.5.6 的
`CONFIG_ESP_SYSTEM_ESP32_SRAM1_REGION_AS_IRAM` 也不依赖芯片 revision。

## 关键证据

- 构建或运行：`evidence/build-summary.txt`、`evidence/config-summary.txt`。
- 产物：`evidence/firmware-sha256.txt`、`evidence/elf-program-headers.txt`
  （IRAM LOAD `0x40080000 + 0x1f71f`）、`evidence/sdkconfig-flags.txt`
  （`CONFIG_ESP32_REV_MIN_3_1=y` 与 SRAM1/Wi-Fi/lwIP/BLE PSRAM 选项均生效）。
- 虚拟设备执行：`evidence/pr-serial-bootloop-redacted.txt`（PR head 循环复位）、
  `evidence/baseline-main-serial-redacted.txt`（main 基线进入 app 并提示 rev3.0 可用
  SRAM1）、`evidence/norev-variant-serial-redacted.txt`（仅去掉门槛后 setup 完成）。
- 采集时间：2026-12-14 17:00–17:12 CST；串口为 262,144 字节上限采样，MAC/内网地址已脱敏。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建摘要、串口摘录、ELF program header、sdkconfig、产物 SHA256
- `patches/`：不适用（只读复核，未向 PR 推送代码）
- `code/`：不适用（复现命令见 `report.md`）

## 未覆盖项

- **hardware `NOT RUN`**：没有 TimerCamera 实机，电池断电 / BM8563 定时唤醒、
  Improv BLE 在 PSRAM 分配下的行为、OV3660 AGC `0x00F8` 暗光取景、20 fps 交接上限
  均未验证。
- 虚拟设备没有 OV3660 模型：基线和新变体都打印 `camera sensor not ready`，并在约 11 s
  后出现 `task_wdt`（基线同样存在，属模型/环境限制），因此**相机画面与取流行为
  `NOT RUN`**，不能据此评价本 PR 的相机调参。
- 未确认作者手上的 TimerCamera 是否为 rev3.1；若存在混合批次，共享 factory 镜像仍必须
  能在 rev3.0 上启动，需实机 `boot: chip revision:` 日志确认。
- 仅使用了 esp32sim `timercamera` 一个 profile，未覆盖 TimerCamera-F 与其他 PCB 变体。
