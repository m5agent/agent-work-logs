# 复现步骤

环境：ESPHome `2026.12.1`（Python 3.13 venv）。仓库 `https://github.com/m5stack/esphome-yaml`，`ref: main`。

## 1. 确认旧路径不存在

```bash
git clone --filter=blob:none --no-checkout https://github.com/m5stack/esphome-yaml.git
cd esphome-yaml
git checkout origin/main
ls examples/voice-assistant
git ls-tree --name-only origin/main examples/voice_assistant   # 无输出
git show --name-status --format= 3f25d8dd29c76bbd3d0753799a6c7041cc2db5cd
curl -s -o /dev/null -w '%{http_code}\n' https://raw.githubusercontent.com/m5stack/esphome-yaml/main/examples/voice_assistant/atom-voices3r-satellite.factory.yaml
curl -s -o /dev/null -w '%{http_code}\n' https://raw.githubusercontent.com/m5stack/esphome-yaml/main/examples/voice-assistant/atom-voices3r-satellite.factory.yaml
```

## 2. 旧路径失败（`evidence/old-path.yaml`）

```yaml
esphome:
  name: old-path-test
esp32:
  board: esp32-s3-devkitc-1
packages:
  remote_package_files:
    url: https://github.com/m5stack/esphome-yaml
    files: [examples/voice_assistant/atom-voices3r-satellite.factory.yaml]
    ref: main
    refresh: 0d
```

```bash
esphome config old-path.yaml
# examples/voice_assistant/atom-voices3r-satellite.factory.yaml does not exist in repository.
# exit 2
```

## 3. 新路径通过（`evidence/new-path.yaml`）

把 `files` 改成 `examples/voice-assistant/atom-voices3r-satellite.factory.yaml` 后：

```bash
esphome config new-path.yaml
# INFO Configuration is valid!
# exit 0
```

## 4. 兼容 YAML stub（仅本地 clone 实验）

在本地仓库 main 分支的旧路径新增 `examples/voice_assistant/atom-voices3r-satellite.factory.yaml`：

```yaml
packages:
  atom-voices3r-satellite: !include ../voice-assistant/atom-voices3r-satellite.factory.yaml
```

提交后把 `old-path.yaml` 的 `url` 指向该本地仓库（`file://` 本地路径），`esphome config` 输出 `Configuration is valid!`（exit 0）。
