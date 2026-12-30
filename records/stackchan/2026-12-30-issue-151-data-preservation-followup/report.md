# StackChan Issue #151 后续：测试固件安装/恢复与数据保留 报告

## 背景

- 来源：https://github.com/m5stack/StackChan/issues/151
- GitHub 回复：https://github.com/m5stack/StackChan/issues/151#issuecomment-8206393673
- 首轮记录：`records/stackchan/2026-12-30-issue-151-battery-cold-boot/`
- 新评论：`JP1RAP` 于 `2026-12-30T01:38:55Z`（comment `8206339851`）发布，问题包括：
  1. 是否能把分析与建议转告 M5Stack 开发团队，请其评估在官方固件中加入软启动/预充电；
  2. 若提供测试固件，能否通过 OTA 安装，保留 personality、对话历史、长期记忆、AI Agent 设置和
     StackChan World 账号绑定，不需要 factory reset / unbind / 擦除数据；
  3. 如何安全恢复原固件而不丢设置、记忆或对话历史；
  4. 是否还有其他可检查/尝试的事项，或是否建议等待固件更新而不换电池/拆机。
- 目标：只回复新增问题，不重复首轮根因分析；语言跟随原帖英文。

## 结论

- 状态：`REVIEW`（code-level verification）。
- **无法确认** M5Stack 内部是否已跟踪/排期、是否有 ETA，或测试固件是否会通过 OTA 发布；公开源码与
  issue 已承载分析，作者可同时联系 M5Stack support 提交正式工程请求。
- **OTA/仅 app 分区更新保留本地数据**：`firmware/partitions.csv` 中 NVS（`0x9000`，`0x4000`）与
  `assets` SPIFFS（`0xA00000`，`4M`）和 `ota_0`/`ota_1` app 槽分离；`firmware/main/hal/utils/ota/ota.c`
  使用 `esp_https_ota_begin/perform/finish` 写非活动 app 槽，`firmware/main/hal/hal_ota.cpp` 的更新流程
  不调用 `nvs_flash_erase()` 或 unbind。
- **本地设置位置**：账号名/设备名在 NVS `account` 命名空间（`hal_account.cpp:16-18, 182-184`）；
  Wi-Fi、舵机、显示/音频、AI.AGENT 运行偏好分别使用 NVS 命名空间/键（`hal_ble.cpp`、`hal_servo.cpp`、
  `stackchan.cc`、`hal_bridge.cc`、`hal.cpp` 等）。账号绑定本身由服务端按设备 MAC/账号维护。
- **云端数据位置**：服务端 `Agent` 包含 `memory`、`character`、`long_memory_switch`、`memory_type` 等字段
  （`server/internal/model/xiaozhi/agent.go:90-115`），对话与消息通过 agent/chat API 保存。
- **必须避免的操作**：Settings 的 `Unbind & Reset` 调用 `/stackChan/device/unbind`，服务端
  `UnbindDevice` 执行 `RestoreDefaultAgent(mac)` 恢复默认模板（`server/internal/service/agent.go:18-38`），
  会重置 agent/personality/长期记忆配置；独立 `Hal::factoryReset()` 调用 `nvs_flash_erase()`
  （`firmware/main/hal/hal.cpp:236-241`），会清空本地 NVS。OTA 两者都不做。
- **恢复方式**：保留当前官方版本镜像；测试前用 `esptool.py read_flash` 做整片备份（包含 NVS/assets）；
  恢复时通过同一 OTA/仅 app 分区路径重装官方版本，必要时 `write_flash` 写回整片备份。恢复 app 不会回滚
  测试期间产生的云端对话/记忆；若曾 unbind/factory reset，本地备份无法恢复服务端 agent 状态。
- **当前建议**：继续 USB 启动后拔线；不建议为这个症状换电池或拆机；不介意风险时可按上述备份流程试
  测试固件，否则等待官方修复合理。可提供当前固件版本（Setup → Firmware → Version）与 USB 启动串口日志。

## 证据

### 分区与 OTA

- `firmware/partitions.csv:3-8`：
  - `nvs, data, nvs, 0x9000, 0x4000`
  - `ota_0, app, ota_0, 0x20000, 0x4f0000`
  - `ota_1, app, ota_1, , 0x4f0000`
  - `assets, data, spiffs, 0xA00000, 4M`
- `firmware/main/hal/utils/ota/ota.c:90,97,123`：`esp_https_ota_begin` / `esp_https_ota_perform` /
  `esp_https_ota_finish`；`firmware/main/hal/hal_ota.cpp:14-75`：版本检查、下载、重启。
- OTA 只能下载更新服务声明为新版本的镜像（`Ota::CheckVersion` / `HasNewVersion`），测试固件是否可用取决于
  M5Stack 是否在服务端发布。

### 本地 NVS 与重置

- `firmware/main/hal/hal_account.cpp:16-18, 159-188, 234-243`：`account`/`username`/`device_name` 读写；
  unbind 成功后清空本地账号键并 `resetAppConfiged()`。
- `firmware/main/hal/hal.cpp:236-241`：`factoryReset()` 执行 `nvs_flash_erase()`。
- `firmware/main/apps/app_setup/workers/account.cpp:70, 121-136`：UI 文案 `Unbind and factory reset`，
  点击后先调用 `unbindAccount()`。

### 服务端 agent/对话数据

- `server/internal/model/xiaozhi/agent.go:90-115`：`Agent` 字段含 `memory`、`character`、`long_memory_switch`、
  `memory_type`、`memory_updated_at`。
- `server/internal/service/agent.go:18-38`：`RestoreDefaultAgent` 按 MAC 查找设备 agent。
- `server/internal/controller/stackchandevice/stackchandevice_v2_unbind_device.go:22-45`：设备侧 unbind
  先调用 `service.RestoreDefaultAgent(mac)`，再调用 XiaoZhi unbind。
- `app/lib/util/XiaoZhi_util.dart` 与 `server/README.MD`：App 通过 agent/chat API 读取对话与消息。

### 执行

- 环境：macOS；`git clone --depth 1 https://github.com/m5stack/StackChan.git` 只读检视；
  `gh api` 读取 issue 与评论；`GET /api/v1/devices` 查询本机 Device Service 能力。
- 结果：
  - issue 仍为 `OPEN`，2 条评论；最新一条为作者 `JP1RAP`，此前 m5agent 回复是首轮，无重复回复。
  - 本机 `stackchan` profile 存在：esp32sim、m5stack-stackchan、320×240、flash/serial/network 功能；
    无含修复的测试固件可供运行，且首轮已确认其电源模型固定 `vbat=4000 mV`、`vin=5000 mV`、
    `charging=true`，不建模 SY7088 升压突入/电池跌落/PMIC 欠压关断。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 未构建固件 |
| flash | NOT RUN | 无实机、无测试固件 |
| transport | NOT RUN | 无实机 |
| device_response | NOT RUN | 无实机/无测试固件 |
| data_behavior | NOT RUN | 未在实机或虚拟设备执行 OTA/恢复 |
| visual_or_physical | NOT RUN | 未实测 |
| review | PASS | 分区表、OTA、NVS、服务端 agent/unbind 源码已核对 |
| delivery | PASS | 记录推送后发布单条英文回复；不关闭 issue、不 push 目标仓库 |

## 验证边界

- 硬件 `NOT RUN`：无 StackChan K151，未验证测试固件、OTA 保留数据或恢复流程。
- 虚拟设备 `NOT RUN`：`stackchan` profile 存在但无修复固件；电源模型也不能表达该故障路径。
- 无法确认 M5Stack 内部排期/ETA、测试固件是否发布、未来固件 NVS schema 兼容性。
- `esptool.py` 命令为通用操作流程；未在 StackChan 实机执行过本记录中的备份/恢复命令。

## 风险与回滚

- 只读分析并发布一条 GitHub 评论；不修改、不 push m5stack/StackChan，不关闭 issue。
- 建议用户避免 Unbind & Reset 与整片擦除；测试前保留完整 flash 备份。
