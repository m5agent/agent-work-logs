# m5stack/esphome-yaml #157 M5Stack StopWatch HMI 复核报告

## 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/157>（作者 `allen1279960730`，draft，OPEN，无既有评论）
- 内容：新增 `common/stopwatch-hmi` 一整套 StopWatch HMI、HAL、字符/图集生成、外部组件 `stopwatch_hw`/`watch_mic`、`examples/hmi/stopwatch-hmi.factory.yaml`、图片与启动音资源，并登记 `.ci/firmware-targets.toml`。共 115 个 stopwatch-hmi 文件，约 10.7k 行。
- 目标：只读复核 PR，按证据优先级尽量做虚拟设备验证，找出合并前阻塞项并给出一条与 PR 同语言的英文回复。

## 结论

- 状态：`PARTIAL`
- 关键判断：
  1. PR 在 ESPHome 2026.12.2 下配置校验与完整 ESP-IDF 构建通过，虚拟 StopWatch 能启动到 Launcher 并响应触摸换页。
  2. 存在合并阻塞：仓库 CI 镜像固定在 ESPHome 2026.12.1，而新增配置要求 `min_version: 2026.12.2`，CI 校验会直接拒绝；外部组件 `bridge.py` 也只针对 2026.12.2 源码匹配。需要在合并前升级 `.ci/docker/Dockerfile` 的镜像 pin，或显式兼容 2026.12.1。
  3. 该 PR 来自 fork，PR workflow 被 `prepare` 守卫跳过，所以 PR 页面不会暴露第 2 点。
- 改动范围：只读检查，未修改 PR、未 push、未关闭条目。

## 证据

### 代码或配置

- `.ci/docker/Dockerfile:5`：`FROM ghcr.io/esphome/esphome:2026.12.1@sha256:9eaa10a0d3995ed5b2d5e019118e2ad6628d3c4e433c827092a3133ccfc8c2ea`
- `common/stopwatch-hmi/stopwatch-hmi-base.yaml:9`：`min_version: 2026.12.2`
- `common/stopwatch-hmi/include/stopwatch_hw/bridge.py:1-24`：声称为 ESPHome 2026.12.2 构建副本适配，`edit()` 对源码精确匹配，不匹配即抛 `Incompatible ESPHome source: ... Use ESPHome 2026.12.2.`
- `.ci/firmware-targets.toml:149-152`：登记 `examples/hmi/stopwatch-hmi.factory.yaml`，未禁用构建。
- `.github/workflows/firmware.yml:63`：fork PR 不进入 self-hosted runner。

### 执行

- 环境：macOS arm64；Python 3.13 隔离 venv 分别安装 ESPHome 2026.12.1 与 2026.12.2；ESP-IDF 5.5.6；本机 Device Service。
- 命令：见 `evidence/repro.md`。
- 结果：
  - 2026.12.1 `esphome config`：exit 2，`Your ESPHome version is too old. Please update to at least 2026.12.2.`
  - 2026.12.2 `esphome config`：exit 0，`INFO Configuration is valid!`；warning 为 GPIO46/45 strapping pin 与 provisioning AP 无 station 凭据窗口。
  - 2026.12.2 `esphome compile`：exit 0，`INFO Successfully compiled program.`；`RAM 43.7% (149335/341760)`，`Flash 79.6% (4123707/5177344)`；`firmware.factory.bin` 4,254,896 B，sha256 `9bedf77a611730e6954f4893448a66fcd7dbab1d9b2867bd953b2792d516e98c`。
  - 虚拟 `stopwatch` profile（simulated/display，CO5300 466×466，touch true）：固件导入后会话进入 `running`；串口显示 ESP-IDF 启动、M5PM1（0x6E）、M5IOE1（0x4F）、显示初始化、CST820 探测（Chip ID 0xb7）、ES8311/i2s 音频初始化、Mooncake 与 AlarmClock/Stopwatch app 创建、`setup() finished successfully!`。截图见 `evidence/frame-launcher.png`（HA Bot 页）；触摸右箭头后切到 Music 页（`evidence/frame-music.png`），触摸中心进入 HA Bot 页并显示 `HA offline`（`evidence/frame-ha-bot.png`）。
  - 虚拟会话以 `DELETE ?purge=0` 停止，历史保留；启动日志中的运行时生成的 Sendspin PSK/client_id 未写入公开记录。

### 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code_level | PASS | 配置、资源生成、外部组件与 CI target 注册检查 |
| host_level_test | FAIL | ESPHome 2026.12.1（CI 固定版本）配置校验被 `min_version` 拒绝 |
| build | PASS | ESPHome 2026.12.2 + ESP-IDF 5.5.6 完整编译并通过 |
| virtual_device | PASS | `stopwatch` profile 启动、Launcher 首帧、触摸换页/进入应用 |
| data_behavior | PARTIAL | Launcher 页面切换与占位离线态确认；HA/语音/音乐未连接 |
| physical_hardware | NOT RUN | 无实机 |

## 验证边界

- 未在 M5Stack StopWatch 实机验证：真实 CO5300 显示时序/颜色、背光、ES8311 声学输出与麦克风、按键、振动、充电与功耗均未覆盖。
- Home Assistant API 未连接，Voice Assistant、Sendspin 音乐、Camera 与 Alarm/StopWatch 业务运行时未验证。
- 触摸仅覆盖虚拟 profile 的 CST820 路径，未覆盖 CST9217 新批次路径。
- CI workflow 在本 PR 上未运行（fork 守卫）；只在本地用分离 venv 复现版本差异，没有在 GitHub Actions runner 上实际运行。
- 未审计全部约 10.7k 行 C++ 的业务细节与第三方引入资源的逐文件许可；只验证了集成链路与构建/启动。

## 风险与回滚

- 只读复核，无上游改动，无回滚动作。
- 若合并前不修正 CI 镜像 pin，main 上的 firmware workflow 会在 StopWatch target 的 Validate configuration 阶段失败。
