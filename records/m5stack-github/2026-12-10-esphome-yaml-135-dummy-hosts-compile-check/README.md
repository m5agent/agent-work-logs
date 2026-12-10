# esphome-yaml #135 Unit/Module 示例改 dummy host 编译测试

- 日期：`2026-12-10`
- 结果：`PASS`（host-level test；硬件、虚拟设备 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/135>
- 源码版本：`parker-int64/esphome-yaml @ 00b5222`（PR head，7 commits；base `m5stack/esphome-yaml@main`）
- 环境：macOS 主机；Python 3.13 venv；ESPHome `2026.11.2`（与 `.ci/docker/Dockerfile` 的镜像 pin 一致，digest `1898bdec…`）；ESP-IDF `5.5.6`（由 ESPHome 下载）；不涉及内网服务与设备

## 结论

PR 把 9 个 Unit/Module 示例（8 个 `examples/sensor/unit-*`，1 个 `module-dual-kmeter`）从完整设备配置
改为 `common/hosts/` 下的 dummy host（仅 `esphome`/`esp32`/`logger`），并在 `.ci/compile-targets.toml`
里启用编译检查。在 CI pin 的 ESPHome 2026.11.2 上，9 个示例全部 `esphome config` 通过且没有
`WARNING`/`ERROR`；两个 host 各取一个代表样例做完整 ESP-IDF 编译，资源数字与 PR 验证表逐字节一致，
说明外部组件确实解析到声明的 7 个 `m5stack/esphome@feat-*` 分支。CI 触发逻辑经实测与描述一致。

未发现阻塞性问题。一个流程缺口：本分支在 fork 里，`firmware.yml` 只对同仓库 PR 执行，
本 PR 的全部 job 被跳过，新增目标不会在本 PR 上跑 CI。

## 关键证据

- 配置校验：9/9 `INFO Configuration is valid!`，`WARNING` 计数为 0
  （`evidence/config/*.log`）。
- 编译（`evidence/compile/*-tail.txt`）：
  - `unit-encoder`（esp32-idf）：RAM 22,068 B / flash 219,635 B，与 PR 表一致。
  - `unit-tmos`（esp32-s3-idf，`sths34pf80` 外部组件）：RAM 50,467 B / flash 238,963 B，与 PR 表一致。
- 外部组件来源：ESPHome 缓存目录的 git remote 均为 `m5stack/esphome.git`，HEAD 分别为
  `fece394`（encoder）、`53eeedb`（joystick2）、`170a9e8`（scroll）、`fcb26d1`（step16）、
  `296ace1`（tmos）、`31a0c21`（acmeasure）、`d022d6e`（dual-kmeter）；每个分支都有
  `tests/components/<name>/`（各 3 个文件）。
- CI 发现逻辑：`firmware_ci.py discover --set examples` 选出 14 个目标；本地制造一次
  `common/hosts/esp32-idf.yaml` 改动 → 仍选 14 个；只改 `examples/sensor/unit-scroll.yaml` → 只选 1 个。
- 本 PR 的 Actions 检查全部 `skipped`（fork PR 的 `if` 条件），`gh pr checks 135` 可复核。

## 文件

- `report.md`：完整报告（环境、命令、逐项结果、未覆盖项）
- `run.json`：结构化记录
- `evidence/config/`：9 个示例的 `esphome config` 日志
- `evidence/compile/`：两次编译的 RAM/Flash/产物摘要

## 未覆盖项

- 硬件验证：`NOT RUN`。这些配置是编译测试，不烧录、不接外设。
- 虚拟设备验证：`NOT RUN`。改动只涉及 YAML 与 CI，不改变固件运行路径；模拟器没有对应外设模型。
- 双通道 KMeter 同时轮询（PR 自己标注的硬件待验证项）未验证。
- 分支上的 `script/test_build_components.py` 未重跑，只核对了 `tests/components/<name>/` 存在。
- 外部 `feat-*` 分支是移动目标，本记录固定的是 2026-12-10 观察到的 SHA。
