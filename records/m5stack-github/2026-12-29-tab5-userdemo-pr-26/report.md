# M5Tab5-UserDemo PR #26 复核报告

## 1. 对象与背景

- 条目：https://github.com/m5stack/M5Tab5-UserDemo/pull/26
  "Select the original Tab5 before ESP-IDF generates sdkconfig"（作者 Forairaaaaa）
- Head：`bf0a332b0a5c1af62c224b2d0a64af3d80b4db16`
- Base：`5bff566f0166032a9c1c5a23644a7ae075028091`
- 关联 issue：#25（原版 Tab5 按 README 首次 `menuconfig` 后选回 rev 1.x 会保留 Tab5X 的
  ESP-Hosted/L2 设置，触发 CMake 检查失败）
- 变动范围：`README.md`、`platforms/tab5/main/CMakeLists.txt` 的错误提示文案、
  `platforms/tab5/sdkconfig.defaults` 注释、新增 `platforms/tab5/sdkconfig.defaults.tab5`；
  未改运行时代码。

## 2. 结论

PR 的修复按描述工作，`PASS`，未发现阻断问题：

1. 原版 Tab5 的 README 构建命令在无 `sdkconfig` 时先加载 `sdkconfig.defaults.tab5`，在
   `sdkconfig` 生成阶段即选中 ESP32-P4 rev <3.0，从而让现有 revision 相关默认值生效。
2. 构建目录隔离有效：项目根目录保留一份不兼容的 `platforms/tab5/sdkconfig` 时，Tab5
   构建仍成功且该旧文件未被改写。
3. Tab5 与 Tab5X 两套配置、镜像 revision 范围、CPU/PSRAM/L2/ESP-Hosted 设置均与 PR
   描述一致；交叉构建后两套 `sdkconfig` 不再互相污染。
4. 两个 CMake 检查的行为保持不变，错误提示已更新为指向 README 的分板命令。
5. 用新构建的原版 Tab5 固件在虚拟 Tab5 上启动到 Launcher，未出现 panic 或 watchdog。

## 3. 环境与证据等级

- 环境：macOS 主机；ESP-IDF `v5.5.7`（commit `90072eb93770b5edeea9fe97456a240fc71645fd`）；
  `riscv32-esp-elf-gcc 14.4.0`。
- 证据等级：
  - `host-level test`（构建与配置验证）：Tab5/Tab5X 完整构建、配置值、镜像头、哈希、
    CMake 守卫与配置保持检查。
  - `virtual-device validation`（启动验证）：本机 Device Service `tab5` profile
    （esp32sim `34bbe61f…`，`m5stack-tab5-auto`）导入 PR head 原版 Tab5 分段固件并启动到
    Launcher。
- 未使用硬件；未改上游仓库、未 push、未关闭条目。

## 4. 执行与结果

### 4.1 构建命令

在 `platforms/tab5` 下执行：

```bash
idf.py -B build-tab5 -D SDKCONFIG=build-tab5/sdkconfig \
    -D "SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.defaults.tab5" build
idf.py -B build-tab5x -D SDKCONFIG=build-tab5x/sdkconfig build
```

- 构建前在 `platforms/tab5/sdkconfig` 放置一份不兼容配置（rev <3.0、ESP-Hosted PSRAM
  缓冲关闭、128 B L2 行），其 SHA-256 在全部操作前后保持一致。
- Tab5 configure 日志显示依次加载 `sdkconfig.defaults` 与 `sdkconfig.defaults.tab5`；
  Tab5X 只加载 `sdkconfig.defaults`。
- Tab5 构建 exit 0，app `0x522060` bytes（49% free）；Tab5X 构建 exit 0，app `0x529b90`
  bytes（48% free）。

### 4.2 配置与镜像头

| 项目 | Tab5 | Tab5X |
| --- | --- | --- |
| rev <3.0 选择 | `y` | 未设置 |
| 最低/最高 revision | v1.0 (`100`) / v1.99 (`199`) | v3.1 (`301`) / v3.99 (`399`) |
| app 与 bootloader 头 min/max rev | `100` / `199` | `301` / `399` |
| CPU / PSRAM | 360 MHz / 200 MHz | 400 MHz / 250 MHz |
| L2 行 | 64 B | 128 B |
| ESP-Hosted 缓冲 | PSRAM | 内部 RAM |
| app SHA-256 | `6def7b93…` | `458b3a97…` |

镜像 checksum 与 validation hash 均有效；Tab5 二进制字符串为 `M5Tab5-UserDemo-WiFi`，
Tab5X 为 `M5Tab5X-UserDemo-WiFi`。完整哈希见 `evidence/build-summary.md`。

### 4.3 配置保持与检查

- Tab5 -> Tab5X -> 再执行 Tab5 构建命令后，`build-tab5/sdkconfig` 与
  `build-tab5x/sdkconfig` 的 SHA-256 均未变化。
- `idf.py -B build-tab5 reconfigure`（不带 `-D`，模拟同一 `-B` 目录下的 menuconfig/flash
  路径）仍解析到 `build-tab5/sdkconfig`，exit 0，配置未变化。
- 复制不兼容配置到独立路径做 configure，仍在 `main/CMakeLists.txt:73` 报错（exit 2），
  新文案指向 README 的分板构建命令。

### 4.4 虚拟设备启动

- 将 Tab5 构建产物按 `0x2000` bootloader、`0x8000` partition table、`0x10000` app
  打包为分段固件并导入 Device Service（firmware ID `462f8aef…`）。
- 创建 `tab5` esp32sim 会话 `d5fe10afdd9f406a8791eb209343ec49`，状态进入 `running`；
  抓取 `tab5-launcher-panel.png` 可见 Tab5 Launcher 界面。
- 串口日志（1952 bytes）只有 ROM/IDF 启动输出、`ledc`/`i2s_common` 初始化告警、电池 RTC
  初始化与虚拟温度传感器越界重复误差；无 panic/abort/watchdog。
- `crash` 诊断：`status=no_evidence`、`panic_count=0`、`task_watchdog_reports=0`，
  复位原因 `POWERON`。

## 5. 未覆盖项与边界

- 物理 Tab5/Tab5X 实机烧录与启动：NOT RUN。
- Tab5X 运行时：NOT RUN（本机仅 rev <3.0 的虚拟 `tab5` profile，无 rev 3.x 虚拟设备）。
- 交互式 curses `menuconfig` 按键操作与真实串口 `flash`：NOT RUN；仅以同 `-B` 目录缓存
  reconfigure 与构建产物确认配置路径。
- 真实 Wi-Fi、摄像头、音频、触摸、USB、RS485 与长稳：NOT RUN；PR 未改运行时代码。
- Windows/PowerShell 命令引号转义：NOT RUN。
- 虚拟设备首轮用旧串口 marker 等待超时（当前 MooncakeUI 构建未输出该 marker），随后
  改为 `running` 状态加抓帧验证；面板抓图为 720x1280 panel-native 方向，属于当前模拟器
  抓帧行为，与本次构建配置改动无关。

## 6. 风险与回滚

本次为只读评审，未改上游仓库、未修改 PR、未执行硬件操作；本地构建目录与临时取证文件可清理。
