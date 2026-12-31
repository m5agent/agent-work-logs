# m5stack 公开仓库记录

| 日期 | 主题 | 结果 | 记录 |
| --- | --- | --- | --- |
| 2026-12-31 | esphome #19 CoreMatrix TM1680 点阵显示评审 | `PARTIAL`（virtual-device validation + host-level test + code-level verification：16x16 帧、位序、调光/关屏/恢复与 `set_hex` 通过；缺 `DOMAIN` 常量，且默认不点亮并示例电源开关未接 M5IOE1；实机 NOT RUN） | [查看](2026-12-31-esphome-pr-19-m5stack-tm1680/) |
| 2026-12-31 | StackChan-BSP #14 `isYawMoving`/`isPitchMoving` 加锁评审 | `PASS`（host-level test：TSan 对照 base 9 races → PR head 0 races；Formatting/Lint PASS，examples 构建 pending；虚拟设备与实机 NOT RUN） | [查看](2026-12-31-stackchan-bsp-pr-14-motion-lock/) |
| 2026-12-30 | esphome #18 Unit 8Encoder RGB 灯平台评审 | `PASS`（virtual-device validation + host-level test + code-level verification：9 路 RGB 寄存器映射/字节序/亮度与关灯回读通过；配置与单测通过；实机 NOT RUN） | [查看](2026-12-30-esphome-pr-18-m5stack-8encoder-rgb-light/) |
| 2026-12-30 | M5_Hardware #24 Voice Pyramid STM32 总线钳位与 stock 探测日志核对 | `REVIEW`（code-level verification：STM32 启动/复位不拉低 SDA/SCL；stock demo 会打印地址表、重试并显示/记录未连接；实机与虚拟设备 NOT RUN） | [查看](2026-12-30-m5hardware-issue-24-stm32-clamp-stock-log/) |
| 2026-12-29 | M5_Hardware #24 Voice Pyramid 音频电源轨与时序核对 | `REVIEW`（code-level verification：原理图与官方 STM32/驱动库确认无 STM32 电源门控，仅 AW87559 RSTN 100 ms 复位脉冲；实机与虚拟设备 NOT RUN） | [查看](2026-12-29-m5hardware-issue-24-pyramid-audio-rail/) |
| 2026-12-29 | M5Tab5-UserDemo #26 原版 Tab5 sdkconfig 选择与分目录构建复核 | `PASS`（virtual-device validation + host-level test：Tab5/Tab5X 构建与配置值/镜像头符合描述；遗留不兼容 sdkconfig 被隔离；交叉构建配置保持不变；虚拟 Tab5 启动到 Launcher 无 panic；实机与 Tab5X 运行时 NOT RUN） | [查看](2026-12-29-tab5-userdemo-pr-26/) |
| 2026-12-29 | M5HAL #6 v2 API 更新（ESP-IDF v6 SPI 修复、流式显示、触摸与板卡）评审 | `PARTIAL`（virtual-device validation + host-level test + build：CoreS3 AutoBoard/显示/背光在虚拟设备 PASS；框架 fake 613/613、静态检查、IDF 6.1 构建 PASS；macOS 上 StreamRxDeadline 2 个新用例时序敏感失败；实机 NOT RUN） | [查看](2026-12-29-m5hal-pr-6-v2-api/) |
| 2026-12-26 | M5Tab5-UserDemo #25 Tab5 构建配置复现 | `PASS`（host-level test：复现 `main/CMakeLists.txt:74` 配置失败；补齐 ESP-Hosted PSRAM 与 64B L2 行后 configure 与完整构建通过；实机/虚拟设备 NOT RUN） | [查看](2026-12-26-tab5-userdemo-issue-25/) |
| 2026-12-26 | esphome #14 Unit RollerCAN I2C 组件与 PID 控件评审 | `FAIL`（code-level verification：目标 m5-dev 缺 ApplyNumber/ApplyButton/`apply=` 与 `put_le32`，number/button 平台无法加载且组件编译失败；虚拟设备与实机 NOT RUN） | [查看](2026-12-26-esphome-pr-14-rollercan-pid/) |
| 2026-12-26 | esphome #13 Unit Roller485 PID 控件评审 | `FAIL`（code-level verification：目标 m5-dev 缺 ApplyNumber/ApplyButton，number/button 平台无法加载；虚拟设备与实机 NOT RUN） | [查看](2026-12-26-esphome-pr-13-roller485-pid/) |
| 2026-12-24 | esphome #11 StopWatch HMI 组件复核 | `PARTIAL`（virtual-device validation：2026.12.2 配置/完整构建 PASS；虚拟 StopWatch 启动、Launcher/触摸换页与 HA Bot 页面 PASS；初始化失败路径健壮性问题；实机/音频/HA NOT RUN） | [查看](2026-12-24-esphome-pr-11-stopwatch-hmi-components/) |
| 2026-12-24 | esphome-yaml #157 M5Stack StopWatch HMI 复核 | `PARTIAL`（virtual-device validation：2026.12.2 构建与虚拟 StopWatch 启动/Launcher/触摸换页 PASS；CI 固定 2026.12.1 与 `min_version: 2026.12.2` 冲突 FAIL；实机与 HA/语音/音乐 NOT RUN） | [查看](2026-12-24-esphome-yaml-157-stopwatch-hmi-review/) |
| 2026-12-22 | AirQUserDemo #20 电池电压 ADC2 校准单元错配与 Wi-Fi 读取失败核对 | `PARTIAL`（code-level verification：确认 GPIO14 属 ADC2 却用 ADC1 特征换算，且 Wi-Fi 活跃时 ADC2 超时返回 raw 0 未处理；虚拟设备与实机 NOT RUN） | [查看](2026-12-22-airquserdemo-20-adc2-calibration/) |
| 2026-12-22 | AirQUserDemo #18 USB deep-sleep 定时器 32 位整数溢出核对 | `PARTIAL`（code-level verification + host-level test：确认 `sleepInterval * 1000000` 在 `int` 溢出，3600 s 预设变为约 584542 年；虚拟设备与实机 NOT RUN） | [查看](2026-12-22-airquserdemo-18-sleep-timer-overflow/) |
| 2026-12-22 | AirQUserDemo #22 电池模式 SEN55 读数时序与 VOC 状态保持核对 | `PARTIAL`（code-level verification：确认约 5 s 即读 SEN55 且无 data-ready/平均，无 VOC 状态保存恢复；虚拟设备与实机 NOT RUN） | [查看](2026-12-22-airquserdemo-22-sen55-battery-mode/) |
| 2026-12-22 | AirQUserDemo #21 低电量关机功能请求核对 | `PARTIAL`（code-level verification：确认仅显示电压、无低电量阈值/提示/关机；虚拟设备与实机 NOT RUN） | [查看](2026-12-22-airquserdemo-21-low-battery-cutoff/) |
| 2026-12-22 | AirQUserDemo #19 RTC 唤醒间隔截断与 8 位计数回绕核对 | `PARTIAL`（virtual-device validation：core2 替代设备复现 I2C_BM8563 1.0.4 截断/回绕；AirQ 固件与 Web UI 源码级核对；AirQ 实机/固件虚拟设备 NOT RUN） | [查看](2026-12-22-airquserdemo-19-rtc-wake-interval/) |
| 2026-12-22 | M5Unit-CardKB2-UserDemo #3 Drone scanner 评审 | `FAIL`（code-level verification + build：esp32c61 构建通过；控制器去重关闭仅首次生效，二次扫描丢失稳定地址广播；实机/虚拟设备 NOT RUN） | [查看](2026-12-22-m5unit-cardkb2-pr3-drone-scanner/) |
| 2026-12-21 | esphome-yaml #155 `voice_assistant` → `voice-assistant` 路径重命名 | `PASS`（code-level verification + host-level test：旧路径复现 `does not exist in repository`；新路径配置校验通过；本地兼容 YAML stub 校验通过；虚拟设备/实机 NOT RUN） | [查看](2026-12-21-esphome-yaml-155-voice-assistant-path-rename/) |
| 2026-12-21 | esphome-yaml #153 PowerHub/CoreS3 更新与 Core2 v1.0/v1.1 配置复核 | `FAIL`（CI/build 阻塞：两新 Core2 factory include 缺失的 `board/system.yaml` 且未登记 `firmware-targets.toml`；CoreS3/PowerHub config+compile PASS，CoreS3 虚拟启动 PASS） | [查看](2026-12-21-esphome-yaml-153-core2-build-ci-blockers/) |
| 2026-12-21 | esphome-yaml #130 三项非阻塞修正复核（`!secret` / 移除 `const` / `ha_time_synced`） | `PARTIAL`（virtual-device validation + build + code-level verification：配置/编译 PASS；虚拟启动与首帧测试卡 PASS；HA 时间同步运行时与实机 NOT RUN） | [查看](2026-12-21-esphome-yaml-130-secret-const-rtc-followup/) |
| 2026-12-20 | uiflow-micropython #138 WebREPL NVS opt-in 与 server URI 复核 | `PARTIAL`（virtual-device validation：StickS3 门控关闭/opt-in 对照 PASS；host-level test 14/14 PASS；`wss://` 未配置 CA 信任为非阻塞发现；实机与其他板 NOT RUN） | [查看](2026-12-20-uiflow-pr-138-webrepl-nvs-gating/) |
| 2026-12-20 | StackFlow #27 JSON 提取/反转义/base64 缺陷复核 | `PARTIAL`（host-level test：原样编译上游 `StackFlowUtil.cpp` 复现字符串截断、代理对错误 UTF-8 与空输入 base64 崩溃；实机/虚拟设备 NOT RUN） | [查看](2026-12-20-stackflow-27-json-unescape-base64/) |
| 2026-12-18 | esphome-yaml #150 Air Quality V1.1 文本颜色改为黑色 | `PASS`（host-level test + build：31 处文本调用补齐 `Color::BLACK`；主机白底 A/B 由灰轮廓变实心黑字；ESP32 factory 配置编译 PASS；虚拟设备/实机 NOT RUN） | [查看](2026-12-18-esphome-yaml-150-color-black/) |
| 2026-12-17 | esphome-yaml #148 ESPHome 2026.12 配置升级复核 | `PARTIAL`（host-level build + code-level review：4 个配置编译 PASS；atoms3u 虚拟启动 PASS；atom-socket 与 main 基线同现模拟器 task watchdog；Station-Bat AXP192 初始化迁移缺口待确认；实机 NOT RUN） | [查看](2026-12-17-esphome-yaml-148-esphome-2026-12-bump/) |
| 2026-12-17 | esphome-yaml #145 ESPHome 2026.12 / ESP-IDF 6.1.1 编译失败与 esp-dl 固定复核 | `PASS`（host-level build verification：完整 Atom VoiceS3R factory 配置复现失败；audio-stack v2026.12.1 + 移除 esp-dl 固定后编译通过；实机/虚拟设备 NOT RUN） | [查看](2026-12-17-esphome-yaml-145-esp-dl-idf61/) |
| 2026-12-16 | esphome-yaml #143 GC0308 AGC 增益修复与语音配置升级复核 | `PARTIAL`（virtual-device validation：5 个 factory 配置构建 PASS；atoms3r-cam 启动/抓帧与增益回读 0x00→0x14 PASS；四款语音配置虚拟启动 PASS；实机成像与音频/HA NOT RUN） | [查看](2026-12-16-esphome-yaml-143-gc0308-gain-voice-bump/) |
| 2026-12-16 | esphome-yaml #142 CI 条件构建与手动发布复核 | `PARTIAL`（host-level test：依赖选择/脚本语法与封装路径 PASS；`.ci/scripts/discover_targets.sh` 未入 `SMOKE_PATHS` 单改选 0 目标；Actions fork PR skipped） | [查看](2026-12-16-esphome-yaml-142-ci-workflow/) |
| 2026-12-16 | M5HAL #5 CI 跟踪 M5Utility main 与同步 commit 记录复核 | `PASS`（code-level verification + PR/fork CI 观察；#4 两项非阻塞建议均已解决；实机/虚拟设备与手动 examples workflow NOT RUN） | [查看](2026-12-16-m5hal-pr-5-ci-m5utility-main/) |
| 2026-12-15 | M5HAL #4 v2 API（LovyanHAL 核心）与 v0 默认共存评审 | `PASS`（host-level tests + host compile fence + PR CI 观察；上游同步 SHA 与 M5Utility 分支引用为非阻塞项；实机/虚拟设备 NOT RUN） | [查看](2026-12-15-m5hal-pr-4-v2-api/) |
| 2026-12-15 | esphome-yaml #141 相机上电时序与 GC0308 默认值复核 | `PARTIAL`（virtual-device validation：AtomS3R-CAM/M12 启动与相机探测 PASS；三款固件配置/编译 PASS；diagnostics 实体移除待作者确认；Unit PoE CAM 运行时与实机 NOT RUN） | [查看](2026-12-15-esphome-yaml-141-camera-power-gc0308/) |
| 2026-12-15 | esphome #10 Unit ByteSwitch/ByteButton 组件评审 | `PASS`（virtual-device validation + host tests + builds：状态位图/极性、LED 模式与单次 REG_COLOR 写入 PASS；实机与自动色寄存器回读 NOT RUN） | [查看](2026-12-15-esphome-pr-10-unit-byte/) |
| 2026-12-15 | esphome-yaml #140 M5Dial v1.1 LVGL HMI 复核 | `PARTIAL`（virtual-device validation：构建/启动/输入送达 PASS；CI firmware target 检查 FAIL；AP 常开宏与配置语义不一致；显示/UI 与实机 NOT RUN） | [查看](2026-12-15-esphome-yaml-140-dial-hmi/) |
| 2026-12-07 | esphome #8 Chain Pedal 组件评审 | `PARTIAL`（host-level test：`pressed` 在连续 LED 帧下饿死；目标构建 PASS；当前 dev rebase 构建 FAIL；虚拟设备/实机 NOT RUN） | [查看](2026-12-07-esphome-pr-8-chain-pedal/) |
| 2026-12-07 | esphome-yaml #130 StickC Plus LDO3 `on_boot` 修复的虚拟设备 A/B | `PASS`（virtual-device validation：加 `on_boot` 首帧为测试卡、去掉后全黑；物理硬件 NOT RUN） | [查看](2026-12-07-esphome-yaml-130-ldo3-onboot-verification/) |
| 2026-12-06 | M5Cardputer #17 Cardputer-ADV 漏中断后键盘事件恢复 | `PARTIAL`（virtual-device validation：stock 复现 INT 持续拉低且按键丢失；PR 版恢复按下/释放、IRQ 正常路径无重复；实机与精确竞态窗口 NOT RUN） | [查看](2026-12-06-m5cardputer-pr17-keypad-interrupt/) |
| 2026-12-01 | M5StopWatch-UserDemo #9 MCUI 迁移（V1.0） | `PARTIAL`（virtual-device validation：构建/启动/Launcher/FluidBox/表盘旋转 PASS；CI clang-format FAIL；C152-V11 与实机 NOT RUN） | [查看](2026-12-01-stopwatch-userdemo-pr-9/) |
| 2026-11-23 | M5Cardputer-UserDemo #48 工具链政策与 ESP-IDF 6.1 构建实测 | PASS（v6.1 真实构建：usb 组件移除 + M5GFX C23 bool 两处失败；5.4.2 构建 NOT RUN） | [查看](2026-11-23-cardputer-userdemo-issue-48-latest-toolchain/) |
| 2026-11-23 | M5Cardputer-UserDemo #48 rich-click/bitarray 构建报错归因 | PASS（host-level 复现检查脚本行为；4.4.6/6.1 构建 NOT RUN） | [查看](2026-11-23-cardputer-userdemo-issue-48-idf-python-env/) |
| 2026-11-23 | esphome-yaml #127 ESPHome 2026.11 addressable light 兼容性 | PARTIAL（2026.11/2026.10 构建 PASS；虚拟设备像素读回 PASS；实机与 LED 输出 NOT RUN） | [查看](2026-11-23-esphome-yaml-pr-127-addressable-light/) |
| 2026-11-23 | AIFlow #6「Run Always」下载路径重复的虚拟设备复现 | PARTIAL（虚拟设备复现；云端上传与实机 NOT RUN） | [查看](2026-11-23-aiflow-issue-6-run-always-path/) |
| 2026-09-18 | 公开仓库零评论 Issue 盘点与可回复性评估 | REVIEW（盘点）+ PARTIAL（5 条 issue 的 host/编译级闭合验证） | [查看](2026-09-18-recent-unanswered-issues/) |

## 说明

本目录记录对 `github.com/m5stack` 公开仓库 Issue 的盘点、核对与验证，供在 Issue 中引用。

记录只包含公开仓库、公开 commit SHA 和公开 API 数据。
