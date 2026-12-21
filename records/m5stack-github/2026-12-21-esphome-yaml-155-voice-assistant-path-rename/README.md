# m5stack/esphome-yaml #155 `voice_assistant` → `voice-assistant` 路径重命名破坏现有配置

- 日期：`2026-12-21`
- 结果：`PASS`（code-level verification + host-level test：复现旧路径失败与错误文本；新路径配置校验通过；本地兼容 YAML stub 方案在 ESPHome 2026.12.1 下校验通过；虚拟设备/实机 `NOT RUN`）
- 工作类型：`issue_triage`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/155>
- 源码版本：`m5stack/esphome-yaml` main `3121795f9a8726817014c512dded19bf0aae5ebf`；重命名提交 `3f25d8dd29c76bbd3d0753799a6c7041cc2db5cd`
- 环境：macOS arm64 主机；ESPHome `2026.12.1`（Python 3.13 venv）
- 回复：https://github.com/m5stack/esphome-yaml/issues/155#issuecomment-7909700545

## 结论

Issue 报告属实。`3f25d8dd`（2026-12-10，`Use dash-only names for example and common configs`）把 `examples/voice_assistant/` 整体重命名为 `examples/voice-assistant/`，5 个 factory YAML 均为 `R100` 纯重命名，且没有任何发布 tag 包含该提交。main 上旧 raw 路径返回 404、新路径返回 200。

用 ESPHome `2026.12.1` 执行 `esphome config`：远程包指向旧路径精确复现 `examples/voice_assistant/atom-voices3r-satellite.factory.yaml does not exist in repository.`（exit 2，错误来自 `esphome/components/packages/__init__.py:305`）；改为新路径后 `Configuration is valid!`（exit 0）。

作者建议的兼容 YAML 方案可行：在本地 main 克隆的旧路径放置 `packages: ... !include ../voice-assistant/atom-voices3r-satellite.factory.yaml` 后，使用旧路径的 `remote_package_files` 校验通过（exit 0）。该实验仅在本地 clone 提交，未改动上游。

同一提交还重命名了 `examples/sensor/` 下 6 个文件和 `examples/kit/` 2 个配置；M5Stack 文档站源码中多个 Home Assistant 页面仍引用旧路径（其中 3 个文件在更早提交已改名），需要同步更新文档。

## 关键证据

- 仓库事实：`evidence/repo-facts.txt`（重命名提交、旧目录文件清单、同提交全部重命名、tag 覆盖、旧/新 raw URL 404/200）。
- 旧路径失败复现：`evidence/old-path-config.log`（ESPHome 2026.12.1，exit 2，报错文本与 issue 一致）。
- 新路径校验通过：`evidence/new-path-config.log`（`Configuration is valid!`，exit 0）。
- 兼容 stub 实测：`evidence/compat-stub.diff`、`evidence/compat-path.yaml`、`evidence/compat-stub-config.log`（exit 0）。
- 文档旧路径引用清单：`evidence/docs-old-path-refs.txt`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：配置样例、ESPHome 校验日志、仓库事实、兼容 stub 与文档引用清单、SHA256SUMS
- `code/repro.md`：复现命令与步骤
- `patches/`：不适用（只读处理 issue，未修改上游仓库）

## 未覆盖项

- **physical hardware `NOT RUN`**：问题是远程包路径解析，不涉及设备运行；未构建或烧录固件。
- **virtual-device validation `NOT RUN`**：没有固件运行路径需要验证，未创建虚拟设备会话。
- **兼容 stub 覆盖范围**：只在本地 clone 上验证了 `atom-voices3r-satellite.factory.yaml` 一个文件的兼容 YAML；其余 4 个 voice-assistant 文件、`examples/sensor/` 与 `examples/kit/` 的旧路径未逐一实测。
- **文档修改**：文档位于独立站点仓库，本次只记录旧路径清单，未修改文档仓库。
