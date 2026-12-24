# m5stack/esphome #11 StopWatch HMI 组件复核报告

## 条目信息

- PR：<https://github.com/m5stack/esphome/pull/11>，标题 `[stopwatch_hw][watch_mic] Add M5Stack StopWatch HMI support`
- 作者：allen1279960730，英文条目
- base：`dev @ b6b50b38f1c0fae5a229a6d6b3e259cb206ccc50`
- PR head：`592608b3a41f70accf621ac0e087635c5eb4e960`（`allen1279960730/esphome@feat-stopwatch`）
- 配套包：`allen1279960730/esphome-yaml@StopWatch`，`528494b1569b3bbeeddd8fa09de4d00bb862364e`
- 处理约束：只读复核；未关闭 PR、未 push、未改他人仓库；只发一条英文评论

## 结果与证据等级

- 证据等级：`virtual-device validation` + `host-level test`（配置/完整构建，含仓库 dev core 构建）+ `code-level verification`
- 结论：`PARTIAL`（虚拟设备与构建 PASS；实机与 HA/音频/语音/音乐 NOT RUN）

## 改动范围

新增两个外部组件：

- `stopwatch_hw`：StopWatch 板级初始化（M5PM1/M5IOE1/CO5300/CST820/CST9217/ES8311/BMI270/RTC）、LVGL/Mooncake 集成、HA 绑定、资源生成与 `voice_assistant` 覆盖副本。
- `watch_mic`：共享 ES8311 音频路径的 microphone/speaker/media_player 平台与音乐解码/HTTP 播放。
- `stopwatch_hw/libraries.json` 固定下载 mooncake、mooncake-ui、mooncake_log、M5GFX 0.2.24、M5IOE1 1.0.8、M5PM1 1.0.6、BMI270/BMM150 等归档并校验 SHA256；`libraries.py` 在构建期解包并注册 IDF 组件与 `minimp3.h`。
- `voice_assistant` 覆盖基于 ESPHome 2026.12.2 源码，加入 `ReplyStream` 与会话中止/首帧标记；仅由配套包显式加载，默认组件未改。
- 配套包 `stopwatch-hmi-base.yaml` 声明 `min_version: 2026.12.2`。

## 构建与验证

### 环境

- macOS arm64；隔离 Python 3.13 venv，ESPHome 2026.12.2；ESP-IDF 5.5.6；Device Service `stopwatch` profile（esp32sim，CO5300 466x466，touch true）。

### 配置与编译

```bash
esphome -s stopwatch_repo allen1279960730/esphome-yaml \
  -s stopwatch_ref StopWatch \
  -s stopwatch_component_repo allen1279960730/esphome \
  -s stopwatch_component_ref feat-stopwatch \
  config examples/hmi/stopwatch-hmi.factory.yaml
```

结果：`INFO Configuration is valid!`；warning 仅为 ESP-IDF 版本非推荐与 GPIO46/45 strapping。

```bash
esphome -s stopwatch_repo allen1279960730/esphome-yaml \
  -s stopwatch_ref StopWatch \
  -s stopwatch_component_repo allen1279960730/esphome \
  -s stopwatch_component_ref feat-stopwatch \
  compile examples/hmi/stopwatch-hmi.factory.yaml
```

结果：完整编译 PASS；app `4,131,639 B`（OTA 槽 79.8%，RAM 43.7%）；`firmware.factory.bin` `4,262,832 B`，sha256 `14e9485619f83b21c9a0f3b377effdad0b891f360d3813d0f1818869dbe8a210`；config_hash `0xee06c931`。

### 虚拟设备

- 上传 `firmware.factory.bin` → firmware import → `POST /api/v1/sessions`（`device_id=stopwatch`，`runtime=esp32sim`）。
- 会话 1：`1ddf622665c84af4bb0dd016d8637308`，启动 running，串口 48,250 B，首帧引导卡；触摸右侧箭头进入 Launcher `HA Bot`；中心点击进入 `HA Bot` 页面（`HA offline`）。停止 `DELETE ?purge=0`。
- 会话 2：`8ec6839bbd304b57bc80f50c0f0060af`，引导卡 → 右侧箭头 Launcher `HA Bot` → 再右侧箭头 `Music` → 左侧箭头返回 → 中心点击 `HA Bot` 页面；全部帧哈希与状态已归档。停止 `DELETE ?purge=0`。
- 串口关键标记：`M5PM1 initialized at address 0x6E`、`HAL-Display display init`、`CST820 detected`、`HAL-Audio i2s init`、Mooncake 2.3.3 banner、`setup() finished successfully`；未见 boot crash、reset loop 或 error 级应用日志。

## 仓库 dev core 构建（host-level test）

用 PR 所在仓库当前 `dev` core（`2027.1.0-dev`，使用 PR 所在仓库的 ESPHome 源码运行）对同一配套包与 PR head 组件执行 `esphome config` 与 `esphome compile`：

- `INFO Configuration is valid!`
- `INFO Successfully compiled program.`；app `4,128,123 B`（Flash 79.7%，RAM 43.7%），`firmware.factory.bin` 生成成功；见 `evidence/build-dev-core-summary.txt`。
- 该构建产物未上传虚拟设备运行；2026.12.2 与 2027.1.0-dev 之外版本 `NOT RUN`。

## 代码级发现（非阻塞健壮性）

1. `esphome/components/stopwatch_hw/watch/hal/hal_display.cpp:182-189`：`_display->init()` 失败后执行 `_display.reset()`，随后仍无条件调用 `_display->setAutoDisplay(false)`，会解引用空指针；失败应 `mark_failed()` 并返回。
2. `esphome/components/stopwatch_hw/watch/hal/hal_ioe.cpp:51-95`：M5IOE1 初始化失败后 `_ioe.reset()`，后续 `ioe_speaker_enable`/`ioe_tp_reset` 等直接解引用 `_ioe`；另有 `while (1)` 持续重试 `L3B_EN` 且无超时，硬件异常时会卡住启动流程。
3. `esphome/components/stopwatch_hw/overrides/voice_assistant/` 为 2026.12.2 完整副本（约 2,000 行），仅在配套包中显式加载；上游 dev 已演进到 2027.1.0-dev，升级需重新对照；PR 未包含 `tests/`。

## 未覆盖项

- **实机 `NOT RUN`**：无 StopWatch 实机；真实 CO5300、背光、ES8311 扬声器/麦克风、CST9217 多指触摸、按键、IMU/RTC 与功耗未验证。
- **HA/语音/音乐/摄像头/闹钟/秒表 `NOT RUN`**：仅验证启动与 Launcher/导航；网络与音频链路未做闭环。
- **CST9217 路径 `NOT RUN`**：虚拟 profile 使用 CST820。
- **ESPHome 版本兼容**：2026.12.2 已验证配置/构建/虚拟启动；仓库当前 dev core（2027.1.0-dev）已验证配置/构建，但该构建产物未做虚拟启动；更高版本 `NOT RUN`。

## 回滚

只读复核，无需回滚；未修改上游仓库或 PR 分支。
