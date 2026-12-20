# m5stack/esphome-yaml #151 AW9523BComponent `input_` 编译失败复现与版本兼容定位

- 日期：`2026-12-20`
- 结果：`PASS`（host-level build verification：ESPHome 2026.11.3 复现同款失败；2026.12.1 或固定旧 commit 后编译通过；实机与虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/151>
- 回复：<https://github.com/m5stack/esphome-yaml/issues/151#issuecomment-7890804344>
- 源码版本：`m5stack/esphome-yaml` @ `5aee91f68bcb5fb11a54a77591eb620708b1d616`；外部组件 `m5stack/esphome@feat-aw9523b` @ `b71965a782ff3c52e6873ea10169212400b3d158`
- 环境：macOS arm64 主机；ESPHome `2026.11.3` 本地 Python 3.13 venv（ESP-IDF 5.5.6）与 ESPHome `2026.12.1` 本地 Python 3.13 venv（ESP-IDF 6.1.1）；ESP32-S3 目标；最小 AW9523B 配置

## 结论

作者 `jimwsmith` 在 ESPHome `2026.11.3` 遇到的外部组件编译错误已用最小配置稳定复现，报错文本与行号（`aw9523b.cpp:173-174: error: ... has no member named 'input_'`）与原 issue 完全一致。

根因不是用户配置或缓存，而是外部组件 `m5stack/esphome@feat-aw9523b` 的 HEAD（`b71965a7`，2026-12-17，`[aw9523b] Adapt to ESPHome 2026.12.0`）已迁移到 ESPHome 2026.12.x 的 `gpio_expander` API：`AW9523BComponent` 继承 `gpio_expander::CachedGpioExpanderComponent<uint8_t, 16>`，后者在 2026.12.x 通过 `GpioExpanderInputs` 提供 `input_[]`；而 ESPHome `2026.11.3` 的 `CachedGpioExpanderComponent` 仍继承旧 `CachedGpioExpander`，没有 `GpioExpanderInputs` 与 `input_` 成员。该分支现在要求 ESPHome `>= 2026.12.0`。

已实测两条修复路径：

1. 升级 ESPHome 到 `2026.12.1`，同一最小配置配合分支 HEAD `b71965a7` 完整编译通过。
2. 必须留在 ESPHome `2026.11.3` 时，把外部组件固定到兼容旧 API 的完整 commit `e089874e737a3450c63f8a9ea9349a00c8d6022a`（2026-11-18，`feat: update aw9523b io expander component`），完整编译通过；短 SHA 不能被 `external_components` 拉取，需 40 位完整 SHA。

## 关键证据

- 失败复现：`evidence/compile-2026.11.3-fail.txt`（ESPHome 2026.11.3，解析到 `feat-aw9523b` HEAD `b71965a7`，`aw9523b.cpp:173/174`，exit 1）
- 升级路径构建：`evidence/compile-2026.12.1-pass.txt`（ESPHome 2026.12.1 / ESP-IDF 6.1.1，exit 0，`firmware.factory.bin` 267,056 B，SHA-256 `2aea643b9b33f431a5e230cd8ebc2b38393acfcf46e3ea738b2bc8419e145b55`）
- 固定旧 commit 构建：`evidence/compile-2026.11.3-pinned-pass.txt`（ESPHome 2026.11.3 / ESP-IDF 5.5.6，外部组件 `e089874e`，exit 0，`firmware.factory.bin` 281,568 B，SHA-256 `1e9d6930cf4439eaecdf600a28d11fe8fa4d55090923f7f70e2a839cc1ff9af6`）
- 源码与 API 核对：`evidence/source-analysis.txt`（2026.11.3 vs 2026.12.1 `cached_gpio.h`/`cached_gpio_component.h` 与分支提交历史）
- 复现工程：`code/test.yaml`、`code/test-pinned.yaml`、`code/repro.md`、`evidence/SHA256SUMS`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：失败/通过编译摘要、源码核对、复现配置与 SHA256SUMS
- `patches/`：不适用（只读定位，未向仓库推送代码）
- `code/`：最小复现配置与步骤

## 未覆盖项

- **hardware validation `NOT RUN`**：这是编译期错误，未烧录任何硬件；也未验证 AW9523B 寄存器读写、GPIO/中断/LED 行为。
- **virtual-device validation `NOT RUN`**：失败路径在生成可导入固件之前即中止；本次仅验证构建，不涉及运行时行为。两条通过路径也未做虚拟设备启动。
- **ESPHome `2026.12.0` 精确版本 `NOT RUN`**：只验证了 `2026.12.1`（以及 `2026.11.3`）；分支提交说明要求 2026.12.0，但未单独安装 2026.12.0 验证。
- **作者完整配置 `NOT RUN`**：作者项目 `heating1` 的完整 YAML 未提供/未构建；复现使用包含同一外部组件与 AW9523B input pin 的最小配置。
- **其他外部组件 `NOT RUN`**：仅验证了 `aw9523b` 组件；`feat-aw9523b` 分支其他内容未纳入最小配置。
