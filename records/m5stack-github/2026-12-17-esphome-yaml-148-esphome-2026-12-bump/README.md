# m5stack/esphome-yaml #148 ESPHome 2026.12 配置升级复核

- 日期：`2026-12-17`
- 结果：`PARTIAL`（host-level build verification + code-level verification；virtual-device boot partial；hardware NOT RUN；发现 Station-Bat AXP192 初始化迁移缺口需实机确认）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/148>
- 评论：<https://github.com/m5stack/esphome-yaml/pull/148#issuecomment-7803394936>
- 源码版本：`m5stack/esphome-yaml` @ `5aee91f68bcb5fb11a54a77591eb620708b1d616`（base main），`parker-int64/esphome-yaml` @ `cb4235a7e77cfd6b5af0ff19d6aeca4c6e2d2554`（PR head）
- 上游外部组件：`m5stack/esphome@feat-axp` @ `e11d2e735c69299a63bed7b744345a4bf3507437`，`m5stack/esphome@feat-powerhub` @ `11d18fbfe540956a3f7c91c51fb3c661355185c2`
- 环境：macOS arm64 主机；ESPHome `2026.12.1` 本地 Python 3.13 venv；ESP-IDF `6.1.1`；xtensa-esp-elf `15.2.0_20251204`；本机 Device Service esp32sim profiles `atoms3u`、`atom-lite`；未接硬件

## 结论

PR head 包含前序已合并 PR #147 的重复提交，按三方合并后相对当前 main 的有效改动为 10 个文件（`.ci` 目标表、四个配置迁移/新增）。四个受影响的 factory 配置在 ESPHome 2026.12.1 下均已验证可配置并完整编译：

- `examples/switch/atom-socket.factory.yaml`：PASS（RAM 55.2%，Flash 68.5%）
- `examples/kit/atoms3u.factory.yaml`：PASS（RAM 41.0%，Flash 32.9%）
- `examples/kit/powerhub.factory.yaml`：PASS（RAM 41.7%，Flash 15.2%）
- `examples/kit/station-bat.factory.yaml`：PASS（RAM 57.5%，Flash 16.3%；本地编译用系统字体临时替换 `gfonts://Share Tech Mono`，因评审环境无法访问 Google Fonts；PR 中仍保留原 gfonts 配置）

虚拟设备验证为部分完成：`atoms3u` profile 上启动到 `setup() finished successfully!`、`reset_count=0`、项目版本 `2026.12.1`；`atom-socket` 在可用的 `atom-lite` profile 上能进入 `setup()`，但随后触发 task watchdog 重启循环，当前 main 基线固件在同一 profile 上复现相同行为，不能归因于本 PR。`Station-Bat` / `PowerHub` 在实时 45 个虚拟设备 profile 中无对应机型，未做运行时验证。

**需要作者确认的迁移缺口（阻塞性风险）**：`common/station-bat-base.yaml` 从本地 `components/m5station_axp192` 改为通用 `m5stack/esphome@feat-axp` 的 `axp192` 组件，但旧组件 `begin()` 中的 M5Station 专用 AXP192 寄存器初始化没有在新配置中重现。通用 `AxpComponent::setup()` 只做探测并调用 `init_chip_()`（基类默认返回 true，AXP192 没有覆写），因此下列旧写入缺失：

- `0x30`：旧组件关闭 VBUS VHOLD 限制并设置 500 mA 限流（`(read & 0x04) | 0x02`），VBUS 存在时再置位 bit7；新配置保留数据手册默认 `6XH`（VHOLD 限制开启）。
- `EXTEN` / M-Bus 5 V 路径：旧组件按 VBUS 状态选择外部输入或内部升压（VBUS 存在时清 EXTEN）；新配置 `boost_5v` / EXTEN 无条件 `boot_on: true`。
- `0x36`：旧组件写入 `0x4C`（长按 1 s、关机延时 4 s），新配置保留默认 `0x5D`（长按 1.5 s、关机延时 6 s；开机时间均为 256 ms）。
- `0x39`：旧组件写入 `0xFC`（充电高温阈值 3.226 V），新配置保留默认 `0x1F`（0.397 V）。

旧 `0x32=0x46` 与数据手册默认一致，未写入不构成差异；旧 `0x82=0xFF` 中的 ADC 位仅在新配置使用的电池电压/电流通道上按需开启，亦不构成功能缺口。由于 M5Station 厂商库 `M5Station/src/AXP192.cpp::begin()` 同样执行上述写入，需确认这些差异是有意简化且已在 Station-Bat 实机验证，或在新组件/配置中补齐等效初始化（至少需要 VBUS/充电/电源键实机日志）。

非阻塞行为变化：PowerHub 从本地 `components/powerhub` 切到 `m5stack/esphome@feat-powerhub` 的 `m5_powerhub` 后，移除了 `Battery Percentage` 传感器与两颗电源指示灯的电压百分比动画，`Battery Charge Status` 指示灯改为仅 `Charging` 时绿色脉冲、其余熄灭，`Charge Power` 开关不再联动 `Battery Charge Light`；上游组件 README 说明协议本身没有 battery level 换算，移除传感器可能是有意为之，需作者确认这些用户可见变化是否符合预期。

## 关键证据

- 配置/构建：`evidence/build-summary.txt`
- Station-Bat / PowerHub 代码级迁移差异：`evidence/source-findings.txt`
- 虚拟设备与基线对照：`evidence/virtual-device-summary.txt`
- 复现步骤：`code/repro.md`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建摘要、源码差异与虚拟设备摘要
- `patches/`：不适用（只读复核，未修改上游）
- `code/repro.md`：复现与验证命令

## 未覆盖项

- **hardware validation `NOT RUN`**：没有 Station-Bat、PowerHub、Atom Socket、AtomS3U 实机；AXP192 供电/充电/温度阈值/电源键/VBUS 路径、HLW8032 计量、继电器、IR、麦克风/语音、Improv/BLE/HA 集成均未实机验证。
- **virtual-device validation 仅部分**：`Station-Bat` 与 `PowerHub` 不在实时 45 个可创建虚拟设备列表中；`atom-socket` 在 `atom-lite` profile 上存在与当前 main 基线相同的 task watchdog 重启问题，无法完成功能运行时验证。
- **旧 ESPHome 版本 `NOT RUN`**：只验证 ESPHome 2026.12.1；未验证 2026.12.0 或更旧版本。
- **字体下载 `NOT RUN`**：评审环境无法访问 Google Fonts，Station-Bat 编译使用本地等宽字体替换，未验证原始 `gfonts://Share Tech Mono` 下载路径。
- **GitHub Actions**：该 PR head 的 Discover targets / matrix check / Upload draft release 均为 `skipped`，没有远端 CI 构建记录。
