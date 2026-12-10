# 报告：m5stack/esphome-yaml #135 — Unit/Module 示例改 dummy host 编译测试

## 1. 背景与目标

PR #135（作者 `parker-int64`，`chore/unit-module-dummy-hosts`，7 commits）把没有 MCU 的
Unit/Module 示例从“完整设备配置”（Wi-Fi/API/OTA/Improv + 本仓库旧组件）改成只做编译测试：

- `common/hosts/esp32-idf.yaml`、`common/hosts/esp32-s3-idf.yaml`：只有 `esphome`、`esp32`、`logger`；
- `common/hosts/i2c/esp32-idf.yaml`（GPIO26/32，Atom Lite/Matrix）、
  `common/hosts/i2c/esp32-s3-idf.yaml`（GPIO2/1，AtomS3/CoreS3）；
- 9 个示例改为 include host + 自己的 `external_components`（7 个 `m5stack/esphome@feat-*` 分支）；
- `.ci/compile-targets.toml` 启用这 9 个目标，`unit-cams3-5mp` 置 `build = false`；
- `.ci/scripts/firmware_ci.py` 的 `COMPILE_INFRA_PATHS` 增加 `common/hosts/`。

复核目标：确认 9 个示例在 CI 使用的 ESPHome 版本上确实能通过配置校验与编译，且 CI 触发逻辑
与 PR 描述一致；不改代码、不关闭 PR。

## 2. 方法

- 克隆 `parker-int64/esphome-yaml` 的 PR head 到临时目录（`00b5222`）。
- 建 Python 3.13 venv，安装 `esphome==2026.11.2`（`.ci/docker/Dockerfile` 里镜像 pin 的版本）。
- 对 9 个示例逐份执行 `esphome config`；对 `unit-encoder`（esp32）与 `unit-tmos`（esp32-s3）
  执行完整 `esphome compile`（ESP-IDF 5.5.6）。
- 用 `firmware_ci.py discover` 复核目标数，并通过临时 commit 实测 `common/hosts/` 与单示例改动的
  目标选择行为。
- 用 GitHub API 核对 7 个 `feat-*` 分支与 `tests/components/` 是否存在。

## 3. 结果

### 3.1 配置校验（9/9 通过）

| 示例 | host | 结果 | WARNING/ERROR |
| --- | --- | --- | --- |
| unit-encoder | esp32-idf | valid | 0 |
| unit-joystick2 | esp32-s3-idf | valid | 0 |
| unit-scroll | esp32-s3-idf | valid | 0 |
| unit-step16 | esp32-idf | valid | 0 |
| unit-tmos | esp32-s3-idf | valid | 0 |
| unit-ac-measure | esp32-s3-idf | valid | 0 |
| module-dual-kmeter | esp32-s3-idf | valid | 0 |
| unit-fader | esp32-s3-idf | valid | 0 |
| unit-tube-pressure | esp32-s3-idf | valid | 0 |

日志见 `evidence/config/`。

### 3.2 编译（2/2 通过，资源数字与 PR 表一致）

| 示例 | RAM | Flash | PR 表 |
| --- | --- | --- | --- |
| unit-encoder | 22,068 B | 219,635 B | 一致 |
| unit-tmos | 50,467 B | 238,963 B | 一致 |

`unit-tmos` 带外部组件 `sths34pf80`，`unit-encoder` 带 `m5stack_unit_encoder`，两个 host
（ESP32 / ESP32-S3）都被覆盖。产物 `firmware.factory.bin`、`firmware.ota.bin`、`firmware.elf` 均生成。

### 3.3 外部组件解析

ESPHome 缓存中的 7 个 external component 仓库 remote 都是 `m5stack/esphome.git`，HEAD：

- `fece394` feat-m5stack-unit-encoder
- `53eeedb` feat-m5stack-unit-joystick2
- `170a9e8` feat-m5stack-unit-scroll
- `fcb26d1` feat-m5stack-unit-step16
- `296ace1` feat-m5stack-unit-tmos（组件名仍为 `sths34pf80`）
- `31a0c21` feat-m5stack-unit-acmeasure
- `d022d6e` feat-m5stack-module-dual-kmeter

每个分支都有 `tests/components/<name>/`（3 个文件：`common.yaml`、`test.cpp`、`test.esp32-idf.yaml` 一类）。

### 3.4 CI 触发逻辑

- `discover --set examples`：14 个目标，与 PR 描述一致。
- 临时提交改 `common/hosts/esp32-idf.yaml`：仍选 14 个（`COMPILE_INFRA_PATHS` 生效）。
- 临时提交只改 `examples/sensor/unit-scroll.yaml`：只选 1 个。

### 3.5 流程缺口：本 PR 的 CI 全部跳过

`.github/workflows/firmware.yml` 的 `prepare`/`build`/`compile-check` 都以
`github.event.pull_request.head.repo.full_name == github.repository` 为前提；本分支在
`parker-int64/esphome-yaml`，因此本 PR 的全部 job 为 `skipped`（`gh pr checks 135` 可复核）。
新增的 9 个目标第一次真正跑 CI 会是在合并后的 `main`，或在 `m5stack/esphome-yaml` 内的分支上
`workflow_dispatch`。

## 4. 其它观察（不阻塞）

- 仍有 6 个已登记示例沿用 2026.11 不再接受的旧写法
  `github://m5stack/esphome-yaml/components`（部分带 `@main`）并保持 `build = false`：
  `atoms3r-cam-example`、`stamp-addon-cam0308`、`stamp-addon-cam3660`、`station-bat-example`、
  `atomic-audio35`、`chain-series`、`switchc6`。同类改写可另开 PR。
- 改写后 `module-dual-kmeter` 不再用 `source: ../components`，仓库本地 `components/dual_kmeter`
  已无 YAML 引用；`components/` 目录本身仍被 5 个示例以 subpath URL 引用，清理只能按组件做。
- 外部组件未写 `refresh`，ESPHome 默认 1 天刷新；日志里可见
  “Skipping update … will refresh on the next run after 23h 55min (refresh: 1d)”。CI 每次用
  独立 data dir，周计划任务也能覆盖分支移动，不构成问题。

## 5. 未覆盖项

- 硬件验证 `NOT RUN`：配置本身就是编译测试，没有可烧录的完整固件。
- 虚拟设备验证 `NOT RUN`：改动只涉及 YAML/CI，运行路径未变；也没有对应外设模型。
- 双通道 KMeter 共享通道选择寄存器的轮询行为（PR 自己标注需硬件确认）未验证。
- 分支上的 `script/test_build_components.py` 未重跑。
- 外部 `feat-*` 分支会移动，本文 SHA 为 2026-12-10 观察值。

## 6. 结论

在 host-level（配置校验 + 两次完整编译）范围内，PR 的声明可复现，未发现阻塞性缺陷；
建议合并前在上游仓库分支跑一次 `workflow_dispatch`，让新增的 9 个目标在 CI 里实际执行。
