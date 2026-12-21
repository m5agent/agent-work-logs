# m5stack/esphome-yaml PR #153 PowerHub/CoreS3 更新与 Core2 v1.0/v1.1 配置复核

- 日期：`2026-12-21`
- 结果：`FAIL`（阻塞项：两个新增 Core2 factory 缺少 include 文件且未登记 CI firmware targets；CoreS3/PowerHub 构建 PASS，CoreS3 虚拟启动 PASS；PowerHub 与实机 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/153>
- 回复：https://github.com/m5stack/esphome-yaml/pull/153#issuecomment-7901098065
- 源码版本：`m5stack/esphome-yaml` PR #153 head `a6f2d7d0e1a3d861d6960f2f96998748fe6f0526`（base main `94496b5ab89195826cb1686e4764e3a03fdf7a8a`）
- 环境：macOS arm64 主机；ESPHome `2026.12.1`（Python 3.13 venv，ESP-IDF `6.1.1`）；本机 Device Service 45 个 profile（含 `cores3`、`core2`；无 `powerhub`）

## 结论

PR #153 存在两个阻塞项：

1. 新增的 Core2 v1.0/v1.1 配置都 include 了不存在的 `common/core2/board/system.yaml`（实际新增文件是 `board/core.yaml`），两个 factory 在 ESPHome 2026.12.1 下 `esphome config` 即失败，无法编译。
2. 两个新 factory 未登记到 `.ci/firmware-targets.toml`，`firmware_ci.py discover --set firmware` 退出 1，报 `factory config is not listed`；fork PR 的 workflow 被跳过，问题会留到合并后触发。

同一 PR 的 CoreS3 配置通过 config/compile，并在 `cores3` 虚拟设备上启动成功、首帧为非黑 320×240 测试卡；PowerHub 配置通过 config/compile，但实时 profile 列表无 PowerHub 机型，运行时未验证。

## 关键证据

- CI 阻塞：`evidence/ci-discover.log`（两条未登记 factory，exit 1）。
- Core2 配置阻塞：`evidence/config-core2-rev0.log`、`config-core2-rev1.log`（缺 `board/system.yaml`，exit 2）。
- 构建：`evidence/build-summary.txt` —— CoreS3 PASS（RAM 48.4%、Flash 20.2%，factory 1,703,136 bytes，SHA-256 `b725a477c5ca1b176330b75a3844f7340a3b73878147831b1009be6d88faf435`）；PowerHub PASS（RAM 41.9%、Flash 15.3%，factory 1,310,080 bytes，SHA-256 `44aa69a0d729f8ee6da1a37a70ddd8a14ed4d5d54a75b8f4f4e36f01e51c5ca1`）。
- 虚拟设备：`evidence/virtual-device-summary.txt`、`evidence/serial-cores3-summary.txt`、`evidence/frame-cores3.png`；CoreS3 session `9fb8202c3a97412bac8584e410099e9d`，`reset_count=0`，首帧 SHA-256 `e3644c265d33d097e97d5b98ece8d8d1cb639ae5cf605937bff83eb5e25cac1e`。
- 诊断实验：仅本地把 include 改为 `board/core.yaml` 后两 Core2 配置 config/compile PASS（`evidence/scratch-include-rename.diff`）；不改变 PR head 结论。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：CI 发现失败日志、配置失败日志、构建与虚拟设备摘要、脱敏串口摘要、首帧图、session 元数据、诊断重命名 diff、SHA256SUMS
- `patches/`：不适用（只读复核，未修改上游）
- `code/repro.md`：复现命令与步骤

## 未覆盖项

- **physical hardware `NOT RUN`**：无 CoreS3/PowerHub/Core2 实机；电源轨、充电、背光、触摸、音频、相机、SD 卡与 M-Bus 输出均未实测。
- **PowerHub virtual-device `NOT RUN`**：实时 45 个 profile 无 PowerHub 机型。
- **Core2 virtual-device `NOT RUN`（PR head）**：PR head 无法构建；诊断固件虽能进入 setup 并在 `core2` profile 输出非黑帧，但随后触发 task_wdt 重启，未与基线对照归因。
- **外部组件为移动分支**：评审时解析到 `feat-axp@40cf0b72ba79a33c8f183886a12a8ad740187e43`、`feat-aw9523b@b71965a782ff3c52e6873ea10169212400b3d158`、`feat-awinic-amp@9f293f45c0e64732f21f5f9243c50503e1cd9273`、`feat-powerhub@69e3097233455f5785c9387b7a5fb8c754d5e8b1`；未固定 commit。
