# m5stack/esphome-yaml #157 M5Stack StopWatch HMI 复核

- 日期：`2026-12-24`
- 结果：`PARTIAL`（virtual-device validation：ESPHome 2026.12.2 配置/完整构建 PASS；虚拟 StopWatch 启动、Launcher 首帧与触摸换页 PASS；CI 固定 ESPHome 2026.12.1 与 `min_version: 2026.12.2` 冲突 FAIL；实机与 Home Assistant/语音/音乐 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/157>
- 源码版本：`m5stack/esphome-yaml` base `main @ 79a438ec9ac2a33bbf763a57f38858773d5e783c`；PR head `allen1279960730/esphome-yaml@37709f4854e0a2ccfc33d94c267bd540c3996dd5`（draft, OPEN）
- 环境：macOS arm64 主机；ESPHome `2026.12.2` / `2026.12.1` 两个隔离 venv；本机 Device Service `stopwatch` 虚拟 profile（esp32sim，CO5300 466x466，触摸）；本地 ESP-IDF `5.5.6`
- 回复：https://github.com/m5stack/esphome-yaml/pull/157#issuecomment-8016748092（仅一条英文评论，PR 保持 OPEN，未 push、未关闭）

## 结论

PR 在 ESPHome `2026.12.2` 下可复现通过：

1. `esphome config examples/hmi/stopwatch-hmi.factory.yaml` 通过（仅有 GPIO46/GPIO45 strapping 与 provisioning AP 窗口两个已知 warning）。
2. `esphome compile` 完整通过，应用段 `4,123,707 B`（OTA 槽占 79.6%，RAM 43.7%），生成 `firmware.factory.bin` `4,254,896 B`，sha256 `9bedf77a…`。
3. 在 `stopwatch` 虚拟设备 profile 上启动成功：串口完成 M5PM1/M5IOE1、CO5300 面板显示初始化、CST820 触摸探测、ES8311 音频与 Mooncake `setup() finished successfully!`；`frame-launcher.png` 显示 `HA Bot` Launcher 首帧（466×466，非黑像素 10.9%）；点击右侧箭头切到 `Music` 页，点击中心进入 `HA Bot` 应用页（显示 `HA offline`）。

**合并阻塞项：CI 镜像版本与 PR 要求不一致。**

- `.ci/docker/Dockerfile:5` 固定 `ghcr.io/esphome/esphome:2026.12.1@sha256:9eaa10a0…`。
- `common/stopwatch-hmi/stopwatch-hmi-base.yaml:9` 要求 `min_version: 2026.12.2`，且 `common/stopwatch-hmi/include/stopwatch_hw/bridge.py` 明确按 ESPHome `2026.12.2` 的 `voice_assistant` 源码做字符串匹配改写。
- `.ci/firmware-targets.toml:149-152` 已登记该 factory target（未设 `build = false`），`firmware_ci.py discover` 列出 24 个 firmware target。
- 在 `2026.12.1` 上执行同一 `esphome config` 直接失败（exit 2）：`Your ESPHome version is too old. Please update to at least 2026.12.2.`。
- 该 PR 来自 fork，`.github/workflows/firmware.yml:63` 的 `prepare` 守卫会跳过 PR workflow，所以 PR 页面看不到该失败；合并后 main 构建仍会命中。

建议合并前把 `.ci/docker/Dockerfile` 的 image tag/digest 升级到 `2026.12.2`（或降低 `min_version` 并让 `bridge.py` 显式兼容 2026.12.1，但按当前代码需升级镜像）。

## 关键证据

- `evidence/config-2026.12.1-redacted.txt`：CI 固定版本复现版本拒绝（exit 2）。
- `evidence/config-2026.12.2-redacted.txt`：2026.12.2 配置校验通过（exit 0）。
- `evidence/build-summary.txt`：完整编译摘要与产物大小/占用。
- `evidence/ci-targets.txt`：`firmware_ci.py discover` 输出，含新 StopWatch target。
- `evidence/session-summary.txt`、`evidence/serial-excerpt.txt`：虚拟设备会话状态、启动串口摘录（已去掉运行时密钥）。
- `evidence/frame-launcher.png`、`evidence/frame-ha-bot.png`、`evidence/frame-music.png`：Launcher 首帧与两次触摸导航结果。
- `evidence/repro.md`：复现命令。
- 配置日志中的仓库绝对路径与设备 mDNS 名称已脱敏；串口摘录已去掉运行时生成的 Sendspin 密钥。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：配置/构建日志、CI 发现结果、虚拟设备串口/截图/会话摘要
- `patches/`：不适用（只读复核，未向 PR 推送代码）

## 未覆盖项

- **physical hardware `NOT RUN`**：无 M5Stack StopWatch 实机；真实 CO5300 面板、背光、ES8311 扬声器/麦克风、STOPWATCH 按键与充电/功耗均为作者待确认项。
- **Home Assistant、语音、音乐、摄像头、闹钟/秒表业务 `NOT RUN`**：虚拟会话只验证到 Launcher 首帧与页面切换；HA API/加密连接、Voice Assistant、Sendspin 音乐、Camera 与 Alarm/StopWatch 业务未做闭环验证。
- **触摸控制器覆盖有限**：虚拟 profile 走的是 CST820 兼容路径；新批次 CST9217 多指路径未覆盖。
- **GitHub Actions 实际运行 `NOT RUN`**：fork PR 被 workflow 跳过；未修改上游仓库或推送分支。
