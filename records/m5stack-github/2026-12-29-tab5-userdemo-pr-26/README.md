# M5Tab5-UserDemo PR #26 原版 Tab5 sdkconfig 选择与分目录构建复核

- 日期：`2026-12-29`
- 结果：`PASS`（virtual-device validation + host-level test）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Tab5-UserDemo/pull/26
- 源码版本：`m5stack/M5Tab5-UserDemo @ bf0a332b0a5c1af62c224b2d0a64af3d80b4db16`（base `5bff566f0166032a9c1c5a23644a7ae075028091`）
- 环境：macOS 主机；ESP-IDF `v5.5.7`；`riscv32-esp-elf-gcc 14.4.0`；本机 Device Service `tab5` profile（esp32sim `34bbe61f…`，`m5stack-tab5-auto`）

## 结论

PR 的构建配置修复按描述生效，未发现阻断问题。按 README 新命令从干净目录构建原版 Tab5
时，`sdkconfig.defaults.tab5` 在生成 `sdkconfig` 前选中 ESP32-P4 rev <3.0，实际得到
CPU 360 MHz、PSRAM 200 MHz、64 B L2 行、ESP-Hosted 缓冲位于 PSRAM、最低 revision v1.0；
即使项目根目录留有不兼容的 `platforms/tab5/sdkconfig`，构建仍成功且该旧配置未被改动。
Tab5X 默认配置为 400 MHz / 250 MHz / 128 B L2 行 / 缓冲位于内部 RAM / 最低 revision v3.1。
两套构建目录各自的 `sdkconfig` 在交叉构建和再次构建后保持不变。用新构建的原版 Tab5 固件
在虚拟 Tab5 上启动到 Launcher，无 panic 或 task watchdog。

## 关键证据

- 构建：Tab5 `idf.py build` exit 0，`m5stack_tab5.bin` 0x522060 bytes，app 分区剩余 49%；
  Tab5X `idf.py build` exit 0，`m5stack_tab5.bin` 0x529b90 bytes，剩余 48%。
- 配置与镜像：Tab5 app/bootloader 镜像头 `min_chip_rev_full=100`、`max_chip_rev_full=199`；
  Tab5X 为 `301` / `399`。Tab5 app SHA-256
  `6def7b93ef29969080c7a84c682bafa13cf8562ca7fbb05ce41a0f5a8e2b62d5`；Tab5X app SHA-256
  `458b3a97ad3c0e44d7aa6744739b1f9543fc0b8cf5eb4715e1167f30dba2046a`。
- 配置保护：构建 Tab5、构建 Tab5X、重新执行 Tab5 构建命令及同 `-B` 目录的缓存
  reconfigure 后，`build-tab5/sdkconfig` 与 `build-tab5x/sdkconfig` 哈希均未变化。
- CMake 检查：遗留的不兼容配置组合仍以新的 README 指引报错，configure exit 2。
- 虚拟设备：导入原版 Tab5 分段固件后会话进入 `running`，抓取到 Launcher 画面；
  `panic_count: 0`、`task_watchdog_reports: 0`（会话 ID `d5fe10afdd9f406a8791eb209343ec49`）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/build-summary.md`：构建命令、配置对照、哈希与检查结果
- `evidence/build-tab5-configure-excerpt.log`、`evidence/build-tab5x-configure-excerpt.log`：默认文件加载与构建完成摘要
- `evidence/sdkconfig-tab5-relevant.txt`、`evidence/sdkconfig-tab5x-relevant.txt`：关键配置项摘录
- `evidence/guard-failure.log`：不兼容配置触发 CMake 检查的脱敏日志
- `evidence/virtual-device-summary.md`：虚拟 Tab5 启动观察与限制
- `evidence/tab5-serial-excerpt.txt`、`evidence/tab5-crash-summary.json`、`evidence/tab5-launcher-panel.png`：串口、崩溃诊断与画面证据

## 未覆盖项

- 未烧录到物理 Tab5/Tab5X，也未测试真实 Wi-Fi、摄像头、音频与触摸路径；PR 未改动运行时代码，
  本次虚拟设备验证只确认新构建配置产出的原版 Tab5 固件可以启动到 Launcher。
- Tab5X 运行时 NOT RUN：本机虚拟设备仅有 rev <3.0 的 `tab5` profile；Tab5X 只验证了构建、
  配置与镜像头。
- 未操作交互式 `menuconfig` 界面，也未实际执行串口 `flash`；通过同 `-B` 目录的缓存
  `reconfigure` 与镜像产物确认配置路径。
- 未测试 Windows/PowerShell 下的引号与分号转义。
