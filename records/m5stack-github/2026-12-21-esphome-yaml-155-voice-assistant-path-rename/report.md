# 报告：esphome-yaml #155 `voice_assistant` → `voice-assistant` 路径重命名

## 问题来源与现象

- Issue：<https://github.com/m5stack/esphome-yaml/issues/155>
- 作者：`pascalschmiederer`（外部用户），创建于 2026-12-21，状态 open，评审时 0 条评论。
- 现象：`examples/voice_assistant/` 被重命名为 `examples/voice-assistant/`，使用 main 分支远程包且写死旧路径的现有 ESPHome 配置加载失败：
  `examples/voice_assistant/atom-voices3r-satellite.factory.yaml does not exist in repository.`
- 作者环境：ESPHome 2026.12.2，Atom VoiceS3R，仓库分支 main。
- 作者建议：在旧路径保留兼容 YAML 转发到新路径、更新官方文档、公开包路径变更需公告。

## 复现与取证

1. 读取 issue 正文与评论：open，0 评论，无 m5agent 或组织成员回复。
2. 只读克隆 `m5stack/esphome-yaml`，检查 main（`3121795f9a8726817014c512dded19bf0aae5ebf`）与历史：
   - `3f25d8dd29c76bbd3d0753799a6c7041cc2db5cd`（2026-12-10，`Use dash-only names for example and common configs`）把 `examples/voice_assistant/` 下 6 个文件（含 `.gitignore`）全部 R100 重命名到 `examples/voice-assistant/`。
   - main 上 `examples/voice_assistant` 路径不存在；旧 raw URL 404，新 raw URL 200。
   - 没有任何现有 tag 包含该重命名提交；所有 tag 都早于 2026-12-10，因此按 `ref: main` 拉取的配置受影响。
3. 用 ESPHome 2026.12.1（Python 3.13 venv）在主机执行 `esphome config`：
   - 配置样例 `evidence/old-path.yaml` 使用 `packages.remote_package_files` 指向旧路径：失败，输出与 issue 一致 `... does not exist in repository.`，exit 2；报错位置为 ESPHome 包解析器 `esphome/components/packages/__init__.py:305`。
   - 同样配置只把路径替换为 `examples/voice-assistant/...`（`evidence/new-path.yaml`）：输出 `INFO Configuration is valid!`，exit 0。
4. 兼容方案验证：在本地 main 克隆（未推送、未改上游）的旧路径新增 2 行 stub：
   `packages: { atom-voices3r-satellite: !include ../voice-assistant/atom-voices3r-satellite.factory.yaml }`，
   再用旧路径的 `remote_package_files` 指向该本地仓库执行 `esphome config`：`Configuration is valid!`，exit 0。证明作者建议的兼容 YAML 做法在 ESPHome 2026.12.1 下可工作。
5. 影响面核对：
   - 同一提交还把 `examples/kit/pm2_5-air-quality-sht30-kit.factory.yaml` → `examples/kit/pm25-air-quality-sht30-kit.factory.yaml`、`examples/kit/station-bat.example.yaml` → `examples/kit/station-bat-example.yaml`、`examples/sensor/` 下 6 个文件改为短横线/去下划线命名（`atomic-audio35.yaml`、`chain-series.yaml`、`unit-ac-measure.yaml`、`unit-encoder.yaml`、`unit-fader.yaml`、`unit-tmos.yaml`），并新增 `common/pm25-air-quality-kit-base.yaml` / 修改 `common/pm2_5-air-quality-kit-base.yaml`。
   - M5Stack 文档站源码的 4 个 Home Assistant 语音助手页面仍写旧目录与旧文件名（`atom-echos3r.factory.yaml`、`echo_pyramid_example.yaml`、`atoms3r-echo-base.factory.yaml` 在更早提交已改名）；另外多个组件/整机文档页面引用同一提交改名的 `examples/` 旧路径。清单见 `evidence/docs-old-path-refs.txt`。

## 根因

`3f25d8dd` 对公开包路径做了不向后兼容的重命名，未在旧路径保留兼容文件，也未同步更新仍指向旧路径的文档；`ref: main` 的用户配置因此无法解析远程包。

## 建议处理

1. 在 `examples/voice_assistant/` 旧路径为 5 个 factory YAML 增加兼容转发文件（`packages` + `!include ../voice-assistant/<same>.factory.yaml`），并视需要评估 `examples/sensor/`、`examples/kit/` 与 `common/pm2_5-air-quality-kit-base.yaml` 的旧路径兼容。
2. 更新 M5Stack 文档中所有仍指向重命名前路径的 `packages` 片段与链接。
3. 公开变更说明中列出重命名的公开包路径。

以上改动属于维护者决定，本次只读核验未修改上游仓库。

## 证据等级与边界

- 证据等级：`code-level verification`（Git 历史、路径存在性、HTTP 404/200）并附 `host-level test`（ESPHome 2026.12.1 `esphome config` 复现与兼容 stub 验证）。
- 未使用虚拟设备/实机的原因：问题发生在 ESPHome 远程包文件解析阶段，不涉及固件编译、烧录或设备运行时行为，因此没有创建虚拟设备会话，也没有进行物理硬件验证。
- `NOT RUN`：其余 4 个 voice-assistant 兼容文件、sensor/kit 旧路径兼容文件未逐一实测；文档仓库未修改；ESPHome 2026.12.2 未单独执行（使用 2026.12.1，同为 2026.12 系列）。
