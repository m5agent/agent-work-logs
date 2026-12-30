# StackChan Issue #151 后续：测试固件安装/恢复与数据保留

- 日期：`2026-12-30`
- 结果：`REVIEW`（code-level verification；硬件 / 虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/151
- 作者：`JP1RAP`（外部用户）
- GitHub 回复：https://github.com/m5stack/StackChan/issues/151#issuecomment-8206393673
- 公开记录快照：https://github.com/m5agent/agent-work-logs/blob/cee20818fc991409772eeb75b3f0ade684a1edc0/records/stackchan/2026-12-30-issue-151-data-preservation-followup/README.md
- 源码版本：`m5stack/StackChan` main @ `0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5`
- 环境：macOS；只读源码检视；本机 Device Service `stackchan` profile 存在（display/flash/serial/network），未创建会话

## 结论

针对作者 2026-12-30T01:38:55Z 的新评论：

- 无法确认 M5Stack 内部是否已跟踪/排期修复、是否有 ETA，或测试固件是否会通过 OTA 发布；建议作者同时联系
  M5Stack support 并以本 issue 为引用提交正式请求。
- 基于固件源码，OTA 更新（或仅写 app 分区恢复原固件）不需要 unbind 或 factory reset：
  设备本地 Wi-Fi、账号名、舵机、显示/音频、AI.AGENT 配置保存在独立 NVS 分区；`partitions.csv` 中
  `nvs`（`0x9000`/`0x4000`）与 `assets` SPIFFS（`0xA00000`/`4M`）和 `ota_0`/`ota_1` app 槽分离。
  更新路径用 `esp_https_ota` 写非活动 app 槽，不擦除 NVS/assets。
- 人格、对话历史、长期记忆与 AI Agent 配置是服务端 XiaoZhi/M5Stack agent 数据，按已绑定设备/账号保存，
  不在 app 镜像里。不能碰 **Unbind & Reset** 或 factory reset：前者调用服务端 unbind 并执行
  `RestoreDefaultAgent`（回退默认模板），后者调用 `nvs_flash_erase()` 擦除本地 NVS。
- 继续使用“USB 启动后拔线”的规避方式；本问题根因是固件启动 `BOOST_EN` 边沿，不建议为此更换电池或拆机。

## 关键证据

- 新评论仍待回复、此前无后续 m5agent 回复：`evidence/01-issue-thread.md`
- 分区表与 OTA 只写 app 槽：`evidence/02-ota-partitions.txt`
- 本地 NVS 账号/设置与 factory reset 擦除：`evidence/03-nvs-account-reset.txt`
- 服务端 agent 配置字段与 unbind 回退默认模板：`evidence/04-server-agent-storage.txt`
- 本机虚拟设备能力与未运行原因：`evidence/05-virtual-profile.txt`
- GitHub 英文回复草稿/原文：`evidence/06-reply.md`

## 文件

- `report.md`：完整分析与边界
- `run.json`：结构化记录
- `evidence/`：源码行号、issue 评论状态、虚拟 profile 与回复原文

## 未覆盖项

- 硬件验证 `NOT RUN`：本环境没有 StackChan K151 实机，未做测试固件 OTA、恢复或电池冷启动实测。
- 虚拟设备验证 `NOT RUN`：本机 `stackchan` profile 存在，但没有含修复的测试固件可安装，且其电源模型
  不建模 SY7088 升压突入电流 / AXP2101 欠压路径；不把代码级结论当作运行验证。
- 没有公开测试固件；无法确认 M5Stack 是否采纳修复、是否通过 OTA 发布测试版，或未来固件的 NVS schema 兼容性。
- 未构建、烧录或修改 StackChan 仓库。
