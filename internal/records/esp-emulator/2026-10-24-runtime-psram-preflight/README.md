# FirmwareManifest 与 QEMU Runtime PSRAM Capability 预检

- 日期：`2026-10-24`
- 结果：`PASS`
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ 636db3aacb26410736e4ac41828b51a78ba3dd2d`
- 基线版本：`0aacd1579468e4a899b347ce9e278918cf9095a4`
- 环境：macOS Apple Silicon；Python 3；平台契约测试；无真机

## 结论

FirmwareManifest 的 target hardware capability 检查已延伸到 session 创建时的
runtime memory policy。manifest 声明正数 `target.psram_size` 时，Device
Service 会比较所选 QEMU profile 的有效 PSRAM：

- 普通 QEMU profile 使用声明的 4 MiB 模型；
- Core2 `core2-native-hci` / `core2-native-vhci` 当前使用
  `effective_psram_mib=0`；
- 要求超过有效容量的固件在 QEMU 启动前返回
  `409 unsupported_firmware_capability`；
- issue code 为 `runtime_psram_mismatch`，包含 requirement、available、
  runtime profile 和 memory policy。

网络 evidence 的 `runtime.memory` 同时暴露 requested/effective PSRAM、
policy 和 `physical_cache_psram_timing=NOT RUN`，避免把 QEMU 配置写成物理
PSRAM 等价。

## 关键证据

- 平台套件：`333/333 PASS`；
- runtime coverage、peripheral catalog、QEMU profiles、project snapshot：
  PASS；
- Ruff `E9/F`、compileall、YAML parse、`git diff --check`：PASS；
- GitHub Actions run `40096838238`：两个 job PASS；
- 定向契约覆盖 native-controller 8 MiB requirement 对 0 MiB effective
  memory 的 409 拒绝；
- 真机：`NOT RUN`。

## 文件

- `report.md`：实现、边界和验证
- `run.json`：机器可读记录
- `evidence/verification.summary.json`：聚合校验

## 未覆盖项

- 没有证明物理 8 MiB PSRAM 或 cache timing；
- 没有新增普通 merged 固件的 PSRAM requirement 推断；
- 没有改变 native-controller `-m 0` 策略；
- 真机和 RF NOT RUN。
