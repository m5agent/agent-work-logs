# M5Tab5-UserDemo PR #23 Tab5X support review

- 日期：`2026-12-15`
- 结果：`PASS`（virtual-device validation；Tab5X 为 build/code-level）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Tab5-UserDemo/pull/23
- 源码版本：`m5stack/M5Tab5-UserDemo @ 7166aff4d9e1565f4d4d81a2e6e3e10fd40839c6`
- 环境：macOS 主机；ESP-IDF `v5.5.5` + PR 自带两个补丁；本机 Device Service `tab5` profile（esp32sim `3266dad3…`，`m5stack-tab5-auto`）

## 结论

PR head 的两套配置均构建通过，Tab5 配置（Rev <3.0）在虚拟 Tab5 上完成启动、
V1.0 启动画面、Launcher、触摸打开 I2C Scan、相机预览注入与 Music Test 播放/停止；
未发现阻断问题。唯一需澄清点：默认 Tab5X 镜像继承 ESP-IDF 最低芯片版本 v3.1
（`min_chip_rev_full=301`），与描述中的“revision >= 3.0”不一致；若 Tab5X 存在
P4 rev 3.0，需要在 menuconfig 选 Rev v3.0 或把文档改为 >= v3.1。

## 关键证据

- 构建：Tab5 与 Tab5X 两套配置均 exit 0；app 分区 46% 空闲；无效 sdkconfig 组合
  按设计在 configure 阶段报错。
- 主机测试：`esp_video` 的 `ccm_range` 与 `lsc_wb` 两个 C 测试通过。
- 虚拟设备：启动/重启后 V1.0 `TAB 5` 启动画面与 Launcher 正常；面板触摸原始坐标
  (589,1144) 打开 I2C Scan；相机 P6 夹具预览显示，串口确认 SC202CS 黑电平
  `0x041 -> 0x000` 与 LSC 白平衡日志；Music Test 播放/停止状态切换完成；
  `panic_count: 0`、`task_watchdog_reports: 0`。
- CI：`Formatting Check` 在 head 上为 SUCCESS。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/build-summary.md`：两套构建配置、哈希与主机测试
- `evidence/session-summary.json`：会话与观察摘要
- `evidence/serial-*.log`：串口日志
- `evidence/frames/`：启动、Launcher、I2C、相机、Music 截图

## 未覆盖项

- 实机 Tab5/Tab5X、相机真实光学色偏对照、音频 PCM 输出采集、
  Wi-Fi AP/HTTP 页面与 C6 固件更新、RS485、SD、BLE、桌面构建与长稳。
- Tab5X 运行时：虚拟 Tab5 profile 属 rev <3.0 分支，Tab5X 仅完成构建与镜像配置核对。
