# m5stack/esphome #11 StopWatch HMI 组件复核

- 日期：`2026-12-24`
- 结果：`PARTIAL`（virtual-device validation：ESPHome 2026.12.2 配置/完整构建 PASS；虚拟 StopWatch 启动、引导页、Launcher 首帧、触摸换页与 HA Bot 页面 PASS；仓库 dev core 2027.1.0-dev 配置/构建 PASS；发现初始化失败路径健壮性问题；实机、音频/HA/语音/音乐 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome/pull/11>
- 源码版本：`m5stack/esphome` base `dev @ b6b50b38f1c0fae5a229a6d6b3e259cb206ccc50`；PR head `allen1279960730/esphome@592608b3a41f70accf621ac0e087635c5eb4e960`（OPEN）；配套包 `allen1279960730/esphome-yaml@528494b1569b3bbeeddd8fa09de4d00bb862364e`
- 环境：macOS arm64 主机；ESPHome `2026.12.2` 隔离 venv；ESP-IDF `5.5.6`；本机 Device Service `stopwatch` 虚拟 profile（esp32sim，CO5300 466x466，触摸）

## 结论

PR 在 ESPHome `2026.12.2` 下可复现通过：

1. `esphome config examples/hmi/stopwatch-hmi.factory.yaml` 通过（仅有 ESP-IDF 版本推荐与 GPIO46/45 strapping warning）。
2. `esphome compile` 完整通过，应用段 `4,131,639 B`（OTA 槽 79.8%，RAM 43.7%），`firmware.factory.bin` `4,262,832 B`，sha256 `14e94856…`。
3. 在 `stopwatch` 虚拟设备 profile 上启动成功：串口完成 M5PM1、M5IOE1、CO5300 显示初始化、CST820 触摸探测、ES8311 音频初始化与 Mooncake 2.3.3 启动，`setup() finished successfully`；首帧为引导卡，触摸依次验证 Launcher `HA Bot` 首帧、右滑（右侧箭头）切到 `Music`、左滑返回、中心进入 `HA Bot` 页面。

未发现阻塞本次验证路径的缺陷；另有初始化失败路径健壮性问题：`hal_display.cpp:182-189` 在显示初始化失败并 `_display.reset()` 后仍解引用 `_display`；`hal_ioe.cpp:58,89` 在 M5IOE1 初始化失败时 `_ioe` 为空且后续代码无保护，且 `L3B_EN` 等待循环无超时。建议在初始化失败时标记组件 failed 并设重试上限。`voice_assistant` 覆盖为 2026.12.2 的完整副本，PR 未附 `tests/`；本次另用仓库当前 dev core（2027.1.0-dev）完整构建通过，但该构建产物未做虚拟启动。

## 关键证据

- 构建或运行：`evidence/config-summary.txt`、`evidence/build-summary.txt`
- 虚拟设备执行：`evidence/session-summary.txt`、`evidence/serial-excerpt.txt`
- 帧图：`evidence/frame-guide.png`、`frame-launcher.png`、`frame-music.png`、`frame-ha-bot.png`
- 复现：`evidence/repro.md`、`code/run_virtual.py`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：配置/构建摘要、串口摘录、虚拟会话摘要与帧图
- `code/`：虚拟设备复现脚本
- `patches/`：不适用（只读复核，未向 PR 推送代码）

## 未覆盖项

- **physical hardware `NOT RUN`**：无 M5Stack StopWatch 实机；真实 CO5300 面板、背光、ES8311 扬声器/麦克风、CST9217 多指触摸、STOPWATCH 按键与充电/功耗未验证。
- **Home Assistant、语音、音乐、摄像头、闹钟/秒表业务 `NOT RUN`**：虚拟会话只验证启动与 Launcher/页面导航；HA API、Voice Assistant、音频/音乐播放与录音未做闭环验证。
- **触摸控制器覆盖有限**：虚拟 profile 走 CST820 兼容路径；CST9217 路径未覆盖。
- **ESPHome 2027.1.0-dev 兼容性**：仓库当前 dev core 的完整构建结果见 `report.md`；上游更新后的兼容性仍需维护。
