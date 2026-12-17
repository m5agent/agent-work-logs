# m5stack/esphome-yaml #148 ESPHome 2026.12 配置升级复核报告

## 1. 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/148>（作者 `parker-int64`，PR head `cb4235a7e77cfd6b5af0ff19d6aeca4c6e2d2554`，base main `5aee91f68bcb5fb11a54a77591eb620708b1d616`）。
- 读取时 PR 为 OPEN、无正文、无评论；m5agent 尚未回复。
- PR 包含 5 个提交：首个提交 `3dc0795` 与已合并的 PR #147（main `5aee91f`）内容一致；后续提交为 atoms3u、station-bat、atom-socket、powerhub 配置迁移与 CI target 更新。
- 以三方合并模拟计算，相对当前 main 的有效净改动为 10 个文件：`.ci/compile-targets.toml`、`.ci/firmware-targets.toml`、`common/atom-socket-base.yaml`（新增）、`common/atoms3u-base.yaml`（由 `examples/kit/atoms3u.yaml` 重命名并改写）、`common/powerhub-base.yaml`（新增）、`common/station-bat-base.yaml`（由 `examples/kit/station-bat-example.yaml` 重命名并改写）、`examples/kit/atoms3u.factory.yaml`（新增）、`examples/kit/powerhub.factory.yaml`（改为 package include）、`examples/kit/station-bat.factory.yaml`（新增）、`examples/switch/atom-socket.factory.yaml`（改为 package include）。
- 目标：只读复核配置正确性、构建与可用虚拟设备启动行为，优先使用本机 Device Service；无法运行时验证的部分明确标注原因。

## 2. 改动分析与验证

### 2.1 CI target 表

`examples/kit/atoms3u.yaml` 与 `examples/kit/station-bat-example.yaml` 重命名为 `common/*-base.yaml` 并新增对应 factory 文件，因此从 `compile-targets.toml` 移除旧 example 条目、在 `firmware-targets.toml` 新增 `m5stack-atoms3u` 与 `m5stack-station-bat`，同时取消 `powerhub` 的 `build = false`。用脚本核对 tracked `examples/**/*.factory.yaml` 与 `examples/**/*.yaml`：无缺失、无陈旧条目。

### 2.2 Atom Socket / AtomS3U

- `common/atom-socket-base.yaml` 在旧 relay/HLW8032 基础上新增 I2C 总线、GPIO 用户按键、WS2812 灯、IR 发射器、`ir_rf_proxy` 与 Total Energy 积分传感器；`hlw8032` 的 `current_resistor: 0.001` 与 `voltage_divider: 1.881` 与四颗 470 kΩ / 1 kΩ 分压说明一致（ESPHome `hlw8032` 平台按 `R_upstream / (R_downstream * 1000)` 计算）。
- `common/atoms3u-base.yaml` 保留原 I2C/IR/Coolix/灯/PDM 麦克风，新增 `voice_assistant`（按住按键期间向 Assist 推流，无扬声器）、`ir_rf_proxy`、USB Serial JTAG 日志；把 Improv/provisioning 移入 factory wrapper，符合仓库 package/factory 约定。
- 两个 factory 配置在 ESPHome 2026.12.1 下 `esphome config` 与完整 `esphome compile` 均通过；唯一配置告警为通用的 `provisioning` AP 告警。

### 2.3 PowerHub

- `examples/kit/powerhub.factory.yaml` 改为 include `common/powerhub-base.yaml`，外部组件从仓库本地 `components/powerhub` 切换为 `m5stack/esphome@feat-powerhub` 的 `m5_powerhub`（commit `11d18fbfe540956a3f7c91c51fb3c661355185c2`）。
- 新配置与 `m5_powerhub` schema 对齐：传感器单位 mV/mA、switch/light 显式 `channel`、`m5_powerhub.read_time/write_time` 动作与 `powerhub_rtc` ID、`time` 平台、文本传感器 `vin_status` 等均可通过配置校验并完整编译。
- 生成代码检查：`m5_powerhub` hub 与 `PowerHubTime` 在 setup order 中分别为 801 / 600，`on_boot` priority 250 晚于二者；编译产物 RAM 41.7%、Flash 15.2%，无组件错误。
- 行为变化：相对 main 的旧 factory，新的 base 移除了 `Battery Percentage` 传感器及 `Power L/R` 电池百分比灯效动画；`charge_status` 逻辑从旧的 Charging 绿色脉冲 / Discharging 常绿 / 其他常白，改为 Charging 绿色脉冲 / 其他熄灭；`Charge Power` switch 移除了对 `Battery Charge Light` 的联动控制。上游组件 README 明确协议没有 battery level 换算，故传感器移除可能是为切换到上游组件的有意取舍，但应确认这些用户可见变化。

### 2.4 Station-Bat

- 配置从旧 `m5station_axp192` 切换到 `m5stack/esphome@feat-axp` 的 `axp_base`、`axp192`、`regulator`（commit `e11d2e735c69299a63bed7b744345a4bf3507437`）；使用 `regulator` 配置 DCDC1 3.35 V、EXTEN、LDO2 3.3 V（对应 Station v1.3 文档中 Grove 5 V 由 LDO2 控制），LDO3 作为 backlight output 1800–2800 mV（厂商 `AXP192.cpp` 写 2.8 V）。`minimum_chip_revision: 3.0` 与官方 Station-Bat 规格 `ESP32-D0WDQ6-V3` 一致；`sram1_as_iram` 与 Wi-Fi/lwIP IRAM 选项在 sdkconfig 中启用：`CONFIG_ESP_SYSTEM_ESP32_SRAM1_REGION_AS_IRAM=y`、`CONFIG_ESP32_REV_MIN=3`、`CONFIG_ESP_WIFI_IRAM_OPT=y`、`CONFIG_ESP_WIFI_RX_IRAM_OPT=y`、`CONFIG_LWIP_IRAM_OPTIMIZATION=y`。
- 旧配置（`components/m5station_axp192/m5station_axp192.cpp::begin()`）执行 M5Station 厂商初始化，新通用驱动未覆盖；逐项差异见 `evidence/source-findings.txt`。核心不是编码错误而是功能迁移缺口：`0x30`、`0x36`、`0x39`、VBUS 相关的 EXTEN/M-Bus 电源模式均不再写入。新配置仍然使用电池电压/充放电电流传感器，且 `minimum_chip_revision` 与芯片匹配，但这些寄存器决定 VBUS 限流/VHOLD、电源键时序、充电高温阈值与 5 V 升压路径；在无实机验证时不能假定默认值等价。
- setup order 检查：`i2c_bus` 1000、`pmu` AXP192 900、三个 regulator 与 `backlight_voltage` 800、GPIO switch/GPIO binary sensor 800、`lcd_backlight` 799、`st7789v` 400，电源轨/背光输出早于显示初始化；`bm8563` I2C 设备 600，`on_boot` priority 550 晚于其 setup。
- 构建：ESPHome 2026.12.1 完整编译通过（RAM 57.5%、Flash 16.3%），唯一额外 warning 为既有 `st7789v` 弃用提示；评审环境无法访问 Google Fonts，编译时仅将 `gfonts://Share Tech Mono` 临时替换为本地等宽字体以完成构建，PR 源文件已恢复原样。

### 2.5 合并重复提交

`git diff origin/main pr148 -- common/atom-voices3r-satellite-base.yaml common/atoms3r-voice-*.yaml common/stackchan-voice-assistant-base.yaml common/tab5-hmi/ board core.yaml examples/hmi/tab5-hmi.factory.yaml examples/kit/cores3-base-bsp.factory.yaml` 输出为空；PR 首个提交与 main `5aee91f` 的内容相同，未产生额外净改动。PR 分支落后 main 的 `components/powerhub` #77 改动（main 上更新了本地组件），三方合并会保留 main 版本，不会回退；但 powerhub 配置已不再引用本地组件。

### 2.6 虚拟设备验证

实时 Device Service 列表共 45 个设备 profile，其中不存在 `station-bat`/`station` 或 `powerhub` 对应机型；因此这两个配置无法做虚拟运行时验证。可用的相关 profile 为 `atoms3u`（partial/no-display）与 `atom-lite`（partial/no-display）。

- `atoms3u` PR factory（session `9418c91b60344899b5b8ccd04196b49e`）：启动到 `setup() finished successfully!`，`reset_count=0`，串口报告 `Project m5stack.atoms3u version 2026.12.1`，I2C 扫描无设备、I2S 麦克风与 IR proxy 配置正常；仅出现 BLE 操作耗时告警。
- `atom-socket` PR factory（session `62833fb0e94a4ec187d22566a408c786`）：到达 `setup() finished successfully!`，但在约 10.7 s 后触发 `task_wdt`（loopTask CPU1 未喂看门狗），reset_count=8。使用相同 ESPHome 2026.12.1 构建当前 main 基线 `atom-socket`（session `0646f48ffa5b4cc7a36abcf599f67567`）在同一 `atom-lite` profile 上复现同样的 task watchdog 循环（reset_count=10），属于 profile/模拟器基线问题，不是本 PR 引入；因此 Atom Socket 运行功能未完成验证。

## 3. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 4 个净改动 factory 配置在 ESPHome 2026.12.1 下 config/compile 通过；station-bat 使用本地字体替换 |
| flash | `NOT RUN` | 未烧录实机；虚拟设备仅 atoms3u 完整启动，atom-socket 有基线 task watchdog |
| transport | `NOT RUN` | 未验证 HLW8032 UART 计量、IR、继电器、I2C 外设实际通信 |
| device_response | `NOT RUN` | 未验证 AXP192 寄存器实际回读、充电/电源键/VBUS 行为、INA3221/INA199/MPU6886、麦克风 |
| data_behavior | `NOT RUN` | 未验证电量/电流/电压/Energy 积分、语音推流、HA 实体 |
| visual_or_physical | `NOT RUN` | 未验证 Station-Bat 背光/显示、PowerHub 灯效、Atom Socket WA2812、AtomS3U 无显示外设 |
| code review | `PASS`（发现） | Station-Bat AXP192 初始化差异与 PowerHub 行为变化已用源码/数据手册核对 |

## 4. 未覆盖项与原因

- 硬件验证全部 `NOT RUN`：本任务没有连接任何实机，且本 PR 的 Station-Bat 差异本质上需要实机 I2C/充电/VBUS 观测才能定论。
- Station-Bat / PowerHub 虚拟验证 `NOT RUN`：实时 45 个可创建虚拟设备中无对应 profile，不应使用不匹配机型（如 Core2）代替。
- Atom Socket 虚拟运行 `PARTIAL`：`atom-lite` profile 上 main 基线与 PR 均触发相同的 task watchdog 重启，无法作为 PR 功能回归或通过的证据。
- 仅验证 ESPHome 2026.12.1；未验证 2026.12.0。
- 未验证 Google Fonts 原始下载路径（本地环境无外网访问）。
- 未在实机/HA 上验证语音指令、Improv BLE、IR 气候协议、HLW8032 精度与继电器安全。

## 5. 风险与回滚

- 本复核只读，未修改或推送上游仓库、未关闭 PR、未提交 GitHub review 状态；仅会发布一条英文说明评论。
- Station-Bat 的 AXP192 初始化差异在实机确认前属于合并风险；若后续证明默认值不适用，需要在 `feat-axp` 分支或 YAML 中补回等效初始化（并可保留本地 `m5station_axp192` 路径作为回滚方案）。
- PowerHub 行为变化为配置层迁移取舍，回滚方式为继续使用本地 `components/powerhub` 并将 factory/base 指回原组件源。
