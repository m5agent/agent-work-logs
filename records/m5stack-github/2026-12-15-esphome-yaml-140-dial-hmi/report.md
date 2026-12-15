# m5stack/esphome-yaml #140 M5Dial v1.1 LVGL HMI 复核报告

## 1. 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/140>（作者 `allen1279960730`，
  draft，head `e90efbceefa9d7d28895cf733f89b925612903df`，base
  `2ea8359da486e01e4621f965019046ac60932b05`）。
- 需求：新增 M5Dial v1.1 的 LVGL Home Assistant 控制面板包，按 Tab5 HMI 结构拆分
  `board/`、`services/`、`ui/`、`theme/`，带 15 分钟首次连接 provisioning、
  无内置 API/OTA 凭据、NFC 不启用；包含 20 个 PNG 图标与 Noto Sans SC 字体。
- 目标：只读复核构建声明、仓库集成要求与运行时行为；优先使用本机 Device Service
  虚拟设备验证，无法验证的部分明确标注。

## 2. 结论

- 状态：`PARTIAL`（virtual-device validation + host-level checks）。
- 构建可复现：`esphome config` 通过，`esphome compile` 通过，无编译错误；
  静态 RAM `115,183 B`、应用镜像 `0x21ff80 = 2,228,096 B`、OTA 槽剩余 `46%` 与 PR
  正文完全一致；12 条编译器 warning 为 LVGL 旧 flag API（11 条）与
  `EntityBase::get_preference_hash()` 弃用（1 条，`board/core.yaml:21`）。
- 虚拟设备启动通过：esp32sim `dial` profile 启动到 `setup() finished successfully!`，
  无复位/崩溃；I2C 扫描发现 `0x28`、`0x38`、`0x51`；FT6336U 芯片 ID 85；
  PCF8563 读取正常；LVGL 配置为 240x240；`dial_memory` 内部空闲约 197 KB，
  loopTask 最小栈余 3,502 B、dial_camera 7,212 B、dial_button 2,260 B；
  编码器输入回执显示 2 detents / 8 GPIO edges 已送达 controller。
- 阻断问题 1：新 factory YAML 未登记 `.ci/firmware-targets.toml`，仓库 CI 发现脚本
  直接失败；fork PR 跳过自托管 workflow，所以 PR checks 不会显示。
- 阻断问题 2：`common/dial-v1-1-hmi/board/core.yaml:9` 的
  `build_flags: ["-DUSE_WIFI_AP_PERSISTENT"]` 手动定义 `wifi` 组件内部宏，使配置校验看到的
  `ap_mode: FALLBACK` 与运行时行为不一致，并让 provisioning 窗口到期后 AP 不关闭。
- 次要问题：factory 未设置 `name_add_mac_suffix: true`，多设备部署时固定主机名会冲突。
- 未覆盖：显示帧在虚拟设备上全零（PR 与最小 `mipi_spi` 对照一致），UI 像素与交互行为
  未验证；HA 配网/控制、OTA、相机、实机外设与图标许可均未验证。

## 3. 证据

### 3.1 代码与配置位置

- `examples/hmi/dial-v1-1-hmi.factory.yaml`：`project.name = m5stack.dial-v1-1-hmi`、
  `dashboard_import` 指向 `@main`、`provisioning: timeout: 15min`、`improv_serial:`。
- `common/dial-v1-1-hmi/board/core.yaml:4` 固定 `name: m5dialv1-1-esphome`；
  `:9` `build_flags: ["-DUSE_WIFI_AP_PERSISTENT"]`；`:21` 使用弃用的
  `get_preference_hash()` 做旧音乐绑定迁移。
- `common/dial-v1-1-hmi/services/network.yaml:6-17`：`wifi.ap` 仅配置 SSID 与
  `ap_timeout: 5s`（未写 `ap_mode`，默认 `FALLBACK`）；`api: encryption:` 无 key。
- `.ci/firmware-targets.toml:53-56` 是 Tab5 HMI 条目；缺少
  `examples/hmi/dial-v1-1-hmi.factory.yaml`。`firmware_ci.py` 的 `load_targets()`
  用 `git ls-files` 校验所有 factory YAML 必须登记。
- ESPHome `components/wifi/__init__.py:888-889`：`ap_mode != FALLBACK` 时才
  `add_define("USE_WIFI_AP_PERSISTENT")`；`wifi_component.cpp:674-695` 的
  provisioning 关闭回调在 `#ifndef USE_WIFI_AP_PERSISTENT` 下才调用 `disable_ap_()`；
  `wifi_component.cpp:1020-1042` 的持久 AP 分支不检查 provisioning 关闭状态。
- 硬件引脚与官方 Dial v1.1 文档/M5GFX 板级数据一致：I2C G11/G12、SPI G6/G5、
  DC G4、CS G7、RST G8、BL G9、蜂鸣器 G3、编码器 G40/G41、按键 G42、HOLD G46；
  Display GC9A01A 80 MHz、FT3267 0x38、PCF8563 0x51、USB Serial/JTAG 均匹配。
- 未发现组件/库硬编码凭据；`JPEGDEC` 依赖固定到
  `esphome-libs/JPEGDEC#1.8.4-esphome.4`。

### 3.2 执行

- 环境：macOS arm64；ESPHome `2026.11.3`（`work/.venv-esp`，ESP-IDF `5.5.6`）；
  本机 Device Service esp32sim `dial` profile（`m5stack-dial`，8 MiB flash，无 PSRAM）。
- 命令与结果：
  - `esphome config examples/hmi/dial-v1-1-hmi.factory.yaml` → valid；
    4 条 warning（GPIO46、GPIO3 strapping；provisioning AP 窗口关闭提示；
    `transparency_key` redaction 提示）。
  - `esphome compile examples/hmi/dial-v1-1-hmi.factory.yaml` → success；
    RAM `115,183/341,760 B`、Flash `2,227,987/4,128,768 B`、app 大小
    `0x21ff80`、OTA 槽余 `0x1d0080 (46%)`；factory.bin
    `2,293,632 B`，sha256 `285715f...e2aa`。
  - 主机单测：`c++ -std=c++20 -O2 -Wall -Wextra` 编译
    `common/dial-v1-1-hmi/tests/interaction_test.cpp` 并运行 → PASS（无 warning）。
  - CI 检查：`python3 .ci/scripts/firmware_ci.py discover --set firmware` →
    exit=1，报 `dial-v1-1-hmi.factory.yaml: factory config is not listed in firmware-targets.toml`。
  - 虚拟设备：导入 `dial` merged 镜像并创建 `esp32sim` 会话；~45 s 内无复位。
    串口关键行：`FT6336U touch driver started chipid: 85`、`Setting resolution to 240 x 240`、
    `setup() finished successfully!`、I2C `Found device at address 0x28/0x38/0x51`、
    `internal free=197660 minimum=195872 largest=155648 camera buffers=0 input drops=0`。
    输入：encoder +1/-1 回执 accepted，`device-state` 中 `detents=2, delivered-detents=2,
    gpio-edges=8`；button click 与 touch tap 被服务接受。
  - 显示：`frame.png` 对本 PR 镜像与最小 `mipi_spi` 对照镜像均返回 240x240 全零 PNG
    （248 B，sha256 `4bf6fb04...5832`，输入前后完全一致），因此 UI 帧与交互画面不做判定。
  - 配网窗口变体（本地临时修改，未推送）：将 `provisioning.timeout` 改为 `20s` 后，
    PR 逻辑（含 `-DUSE_WIFI_AP_PERSISTENT`）仅输出 `Window expired; cycle power to reopen window`；
    仅删除该 build flag 的对照还输出 `Provisioning window closed; disabling AP`。

## 4. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | config/compile 通过；RAM/镜像大小与 PR 表格一致；12 条 warning 已列出 |
| flash | `PASS`（虚拟设备） | `dial` merged 镜像导入并启动到 app |
| transport | `PASS`（虚拟设备） | 串口/USB-Serial-JTAG 日志、I2C 扫描 0x28/0x38/0x51、编码器 8 GPIO edges 送达 |
| device_response | `PASS`（虚拟设备） | FT6336U 驱动启动（chipid 85）、PCF8563 读时、LVGL 240x240 初始化、provisioning 超时触发 |
| data_behavior | `NOT RUN` | 显示帧全零，无法观察 UI 状态变化；HA 未接入 |
| visual_or_physical | `NOT RUN` | 无实机；虚拟帧对 PR 与最小对照均全零 |
| review | `FAIL`（CI 集成） | `.ci/firmware-targets.toml` 缺少新 factory；AP persistent 宏与配置语义不一致 |

## 5. 验证边界

- 虚拟设备 `dial` profile 的显示捕获对 `mipi_spi` 路径产生全零帧：PR 镜像和最小
  GC9A01A `mipi_spi` 对照完全一致，因此该现象不归因于本 PR，但意味着无法用画面验证
  LVGL 排版、触摸/旋钮 UI 导航、设置页与相机页。
- 未连接 Home Assistant，因此首次连接 Noise PSK provisioning、HA 手动 IP 配网、
  重启后 PSK 持久化、light/fan/climate/media_player/camera 控制动作、
  camera worker/JPEG 解码与 UI 覆盖均未验证。
- 实机未验证：电池 HOLD 维持、GPIO3 蜂鸣器/strapping、M5Dial v1.1 触摸与显示、AP
  窗口到期后的实机可达性、认证 OTA 与明文 OTA、图标再分发许可。
- 仅复现了作者给出的构建数字与启动链路；作者报告的实机测试为作者声明，未独立复现。
- 本次只读复核未修改 PR 分支，未向任何上游仓库推送代码或关闭 PR。

## 6. 风险与回滚

- 合并前需先补 `.ci/firmware-targets.toml` 条目，否则 main 上的 firmware workflow
  会在 discover 阶段失败。
- 需明确 AP 策略：若要保持 15 分钟 provisioning window，删除
  `-DUSE_WIFI_AP_PERSISTENT`；若要常开 AP，改用受支持 schema 的
  `wifi: ap: ap_mode: ALWAYS_ON` 并补充文档/安全说明，避免依赖内部宏。
- 回滚：本记录不涉及上游改动；若 PR 后续回退，按作者提交回滚即可。
