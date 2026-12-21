# m5stack/esphome-yaml PR #153 PowerHub/CoreS3 更新与 Core2 v1.0/v1.1 配置复核报告

## 1. 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/153>（作者 `parker-int64`，m5stack 组织成员，fork 新建 PR）。
- 读取时 PR 为 OPEN、无评论、无 review；fork PR 的 4 个 workflow job 均为 `SKIPPED`。
- PR head：`a6f2d7d0e1a3d861d6960f2f96998748fe6f0526`；base main：`94496b5ab89195826cb1686e4764e3a03fdf7a8a`。
- 改动：PowerHub 配置更新、CoreS3 配置迁到 `common/cores3-bsp-base.yaml` 并升到 ESPHome 2026.12、新增 Core2 v1.0（AXP192）与 v1.1（AXP2101）配置及两个 factory 示例。
- 目标：只读核对配置与 CI 登记、在以 CI 镜像同版本的 ESPHome 2026.12.1 下构建，并在可用虚拟设备上启动验证。

## 2. 结论

**FAIL（阻塞合并）**：两个新增 Core2 factory 配置在 `esphome config` 阶段即因缺少被 include 的文件而失败，且 `.ci/firmware-targets.toml` 未登记这两个新 factory，CI target 发现也直接失败。CoreS3 与 PowerHub 的配置在 ESPHome 2026.12.1 下均通过配置校验与完整编译；CoreS3 在 `cores3` 虚拟设备上启动到 `setup() finished successfully!` 并输出非黑测试卡首帧。

阻塞项两条：

1. **缺少 `common/core2/board/system.yaml`**：`common/core2/core2-bsp-v1-rev0.yaml:6` 与 `core2-bsp-v1-rev1.yaml:6` 均写 `board: !include board/system.yaml`，但 PR 实际新增的是 `common/core2/board/core.yaml`，仓库内不存在 `board/system.yaml`。ESPHome 2026.12.1 对两个 factory 均报 `Error including file 'board/system.yaml'`，无法进入编译。本地临时把 include 改为 `board/core.yaml` 后，两个配置均 `Configuration is valid!` 且完整编译通过（仅诊断实验，不代表 PR head 可通过）。
2. **`.ci/firmware-targets.toml` 未登记两个新 factory**：PR 新增 `examples/kit/core2-bsp-v1-rev0.factory.yaml` 与 `core2-bsp-v1-rev1.factory.yaml`，但未更新 target 表。按仓库规则每个 `examples/**/*.factory.yaml` 必须登记；运行 CI 的 `firmware_ci.py discover --set firmware` 以退出码 1 失败，报两条 `factory config is not listed in firmware-targets.toml`。由于 fork PR 的 self-hosted workflow 被跳过，该问题不会在 PR 检查中暴露，但会阻断合并后的 main 构建工作流。

## 3. 逐项核对

### 3.1 CoreS3（PASS，virtual-device validation）

- `examples/kit/cores3-base-bsp.factory.yaml` 改为 include `common/cores3-bsp-base.yaml`，保留 provisioning/Improv/Wi-Fi on_connect 等 factory 层包装；`min_version` 升到 2026.12.0，project version 为 2026.12.1。
- 外部组件在评审时解析到：`feat-axp` `40cf0b72ba79a33c8f183886a12a8ad740187e43`、`feat-aw9523b` `b71965a782ff3c52e6873ea10169212400b3d158`、`feat-awinic-amp` `9f293f45c0e64732f21f5f9243c50503e1cd9273`。
- 原 `on_boot` PMIC 初始化 lambda 改为组件开关（`dcdc_uvp_shutdown` ALWAYS_OFF、`ts_external_input` ALWAYS_ON），`power_path_apply` 脚本重写为索引位逻辑与 `delay_microseconds_safe` 脉冲；配置校验与编译均通过，未发现编译期问题。
- 构建：ESPHome 2026.12.1 config/compile PASS；RAM 48.4%（165,241/341,760），Flash 20.2%（1,637,489/8,126,464）；`firmware.factory.bin` 1,703,136 bytes，SHA-256 `b725a477c5ca1b176330b75a3844f7340a3b73878147831b1009be6d88faf435`。
- 虚拟设备：本机 Device Service `cores3` profile（esp32sim，320×240，simulated/display），session `9fb8202c3a97412bac8584e410099e9d`；`state=running`、`reset_count=0`；串口出现 `Setup display took 155ms`、`FT6336U touch driver started chipid: 85`、`setup() finished successfully!`、`Project m5stack.cores3-base-bsp version 2026.12.1`；I2C 扫描到 `0x21/0x23/0x34/0x38/0x40/0x51/0x58/0x69`；首帧 320×240 PNG 有 62,322 个非黑像素、多色测试卡（SHA-256 `e3644c265d33d097e97d5b98ece8d8d1cb639ae5cf605937bff83eb5e25cac1e`）。

### 3.2 PowerHub（build PASS / virtual-device NOT RUN）

- `common/powerhub-base.yaml` 与最新 `m5stack/esphome@feat-powerhub`（`69e3097233455f5785c9387b7a5fb8c754d5e8b1`，README 已迁移 `rs485_can_direction` 到 select、`charge_status` 到 binary_sensor）对齐：新增 `refresh: 0s`、诊断类别、LED 供应 switch 模板、内部灯实体与 provisioning 状态灯效；移除了 `battery_level.capacity_mah: 2000`，回落为组件 README 描述的默认电压映射（非阻塞行为变化，请确认是否有意）。
- 构建：ESPHome 2026.12.1 config/compile PASS；RAM 41.9%（143,238/341,760），Flash 15.3%（1,244,434/8,126,464）；`firmware.factory.bin` 1,310,080 bytes，SHA-256 `44aa69a0d729f8ee6da1a37a70ddd8a14ed4d5d54a75b8f4f4e36f01e51c5ca1`。
- 实时 45 个 Device Service profile 中没有 PowerHub 对应机型，virtual-device validation `NOT RUN`。

### 3.3 Core2 v1.0 / v1.1（FAIL，config/build 与 CI 均阻塞）

- `common/core2/core2-bsp-v1-rev*.yaml` 第 6 行 include 的 `board/system.yaml` 不存在，实际新增文件为 `board/core.yaml`；两个 factory 均在配置解析阶段失败，PR head 无固件可构建。
- 本地诊断副本仅把 include 改为 `board/core.yaml` 后：两配置 config PASS，完整编译 PASS；v1.0 RAM 61.7%（76,888/124,580）、Flash 19.8%（1,611,755/8,126,464）；v1.1 RAM 61.0%（76,024/124,580）、Flash 19.8%（1,605,423/8,126,464）。
- 诊断固件在 `core2` profile（`runtime_variant` 分别为 `axp192` 与 `axp2101`）上均到达 `setup() finished successfully!` 并前 320×240 画面非黑（51,986 个非黑像素），随后约 11 秒触发 `task_wdt`（loopTask CPU1）重启、`reset_count=2`。该 watchdog 未与未改动基线做对照，不能归因于本 PR；且 PR head 本身无法构建，不能作为运行时通过证据。
- 另有 Core2 `ft633x6` 中断脚 GPIO39 上电出现 `gpio_pullup_en(89): GPIO number error (input-only pad has no internal PU)` 日志（诊断固件阶段）；建议作者确认 `interrupt_pin` 的上下拉配置，但不作为当前主要阻塞。

### 3.4 其他文件

- PR 仅改 YAML 与新增配置，未改 `.ci/firmware-targets.toml`（阻塞项 2）或 `.ci/compile-targets.toml`。
- `examples/kit/cores3-base-bsp.factory.yaml` 从长配置改为 package wrapper，原配置逻辑迁入 `common/cores3-bsp-base.yaml`；构造后的功能实体与传感器仍保留。

## 4. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| CI target discovery | FAIL | `firmware_ci.py discover --set firmware` 退出 1，两个新 factory 未登记 |
| build (CoreS3) | PASS | ESPHome 2026.12.1 config + 完整 compile |
| build (PowerHub) | PASS | ESPHome 2026.12.1 config + 完整 compile |
| build (Core2 v1.0/v1.1) | FAIL | `board/system.yaml` 缺失，config 退出 2；诊断重命名后 config/compile PASS |
| virtual-device (CoreS3) | PASS | `cores3` esp32sim 启动成功、reset_count=0、非黑测试卡首帧 |
| virtual-device (PowerHub) | NOT RUN | 45 个实时 profile 中无 powerhub 机型 |
| virtual-device (Core2) | NOT RUN（PR head） | PR head 无法构建；诊断固件启动后遇 task_wdt，未归因 |
| hardware validation | NOT RUN | 无实机，未验证物理电源轨/背光/触摸/音频/相机/充电 |

## 5. 未覆盖项与风险

- **hardware validation `NOT RUN`**：CoreS3/PowerHub/Core2 实机的电源时序、AXP192/AXP2101 充电与升压、背光、触摸、音频、相机、SD 卡、M-Bus 输出等均未测量。
- **PowerHub virtual-device `NOT RUN`**：设备服务无对应 profile。
- **Core2 运行时未验证**：PR head 配置失败；诊断固件只证明修正 include 后能构建并进入 setup，之后的 task_wdt 需要单独用 main/既有基线对照归因。
- **外部组件为可移动分支**：`feat-axp`/`feat-aw9523b`/`feat-awinic-amp`/`feat-powerhub` 分别解析到上述 commit；未固定 hash，后续可能漂移。
- **已知非阻塞变化**：PowerHub `Battery Percentage` 不再配置 `capacity_mah: 2000`，使用组件默认电压换算；CoreS3 多个配置实体改为 `internal`，PowerHub 灯效与 `LED Power` 控制路径重写。

## 6. 建议

1. 将 `common/core2/core2-bsp-v1-rev{0,1}.yaml` 的 `board/system.yaml` 改为 `board/core.yaml`（或补上名为 `system.yaml` 的文件）。
2. 在 `.ci/firmware-targets.toml` 补登记两个 Core2 factory（给出稳定 asset 名与 title）。
3. 本地复跑 `.ci/scripts/firmware_ci.py discover --set firmware` 与 `esphome config/compile`，确认两项阻塞解除后再合并。
