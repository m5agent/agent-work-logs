# StackChan #143 Pomodoro 第四轮：短休结束等待与扬声器所有权复验

- 日期：`2026-12-10`
- 结果：`PARTIAL`（短休结束后的暂停/恢复行为在虚拟设备通过；同帧点击与扬声器所有权仅代码级）
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#143](https://github.com/m5stack/StackChan/pull/143)（作者 gianpaj，只读复验）
- 源码版本：`79330a15f8e1434ac1027951e138cdecc840f40f`（PR head），base `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service 的 `stackchan` profile（esp32sim，ESP32-S3，16 MiB Flash，ILI9342 320x240，BMI270 已建模）

## 结论

作者针对维护者提出的两个边界情况推送了修复：`0bb9023` 先结算过期相位再处理输入，
`79330a1` 让提示音与麦克风测试共享同一个扬声器所有者；另有 `a2ccc37` 让短休结束后的
工作相等待点头或点击。本轮只读复验未发现新的阻塞问题。

- **短休结束（`a2ccc37`）**：虚拟设备上通过。跳过工作相进入 `Break 04:59`，关闭到启动器；
  短休归零时播放相位提示音（codec 输出使能 720 ms，无 panic），重新打开应用显示
  `25:00` + `Nod to focus` 的暂停态；点击后从完整 25:00 开始。跳过的轮次不计点，与之前一致。
- **同帧点击（`0bb9023`）**：代码级确认 `onRunning()` 的顺序已改为 `tick → handle_input → tick`；
  宿主测试覆盖了「到期瞬间点击暂停下一相」的场景并通过。通过 HTTP 注入无法稳定命中
  「deadline 已过、本帧尚未 tick」的毫秒级窗口，因此该竞态没有独立运行时复现。
- **扬声器所有权（`79330a1`）**：代码级核对一致（单一 owner、忙时丢弃、麦克风测试等待、
  cleanup 在 Chime 持有时不关输出），但**运行时未复验**。本 profile 的麦克风输入在本轮不可用：
  打开 Setup → Hardware Test → Microphone 后每次波形读取都返回 `ESP_FAIL`，日志刷屏，
  屏幕不再响应 Back 点击；该 profile 也不提供扬声器 PCM 采集，无法测提示音是否被截断。

验收层级：`build` + `virtual-device validation`（仅短休结束行为）；其余为 `code-level verification`。
没有实机、没有声学采集。

## 关键证据

- 构建：ESP-IDF v6.1，app `0x39d9b0`（3,791,280 B），assets `2,455,981` B；合并镜像
  12,941,741 B，SHA256 `b1e5945ae1a49cca785183a14e45fa66698b48283647d86db13b6ead593d2841`；
  无新增告警。宿主测试 `2/2` 通过（`motion_math_test`、`pomodoro_test`）。
- 手势跳过：串口 `holding left` → `return upright` → `cooldown ... skip`，画面进入
  `Break 04:59`，四颗点全灰。
- 短休归零：guest `1704067533433` 打印 `phase chime`，codec 在 `I (333667)` 启动、
  `Set output enable to true`，`I (334387)` 关闭，共 720 ms；`I2S TX 24000 Hz MONO`。
  没有 `Guru Meditation`；`crash.json` 显示 `panic: null`、`panic_count: 0`、
  `task_watchdog_reports: 0`、`reboot_requests: 0`，仅一次 `POWERON`。
- 重新打开：`25:00`、`Nod to focus`、灰色暂停态；点击后 `24:59`、`Focus`、橙色首点亮起。
- 麦克风页：打开后串口出现连续的
  `CoreS3AudioCodec::Read ... esp_codec_dev_read ... ESP_FAIL`；带 16 kHz WAV 夹具的会话
  同样失败，Back 点击不生效。该路径无法用于所有权复验。

## 文件

- `report.md`：完整报告（代码核对、运行过程、证据、边界）
- `run.json`：结构化记录
- `evidence/`：短休、启动器、暂停态、点击后截图，串口摘要，crash.json，构建与宿主测试输出

## 未覆盖项

- 实机 StackChan/CoreS3：`NOT RUN`。
- 提示音可听性、音量与声学：`NOT RUN`；该 profile 无扬声器 PCM 采集。
- 伺服摇头、RGB 灯、8° 偏摆：`NOT RUN`。
- 完整 25/5/15 周期、长休三段音、第四轮跳过：`NOT RUN`（相关逻辑仅宿主测试覆盖）。
- 到期瞬间同帧点击的运行时复现：`NOT RUN`；仅代码顺序与宿主测试。
- 扬声器所有权（等待、丢弃、cleanup 保留输出）：`NOT RUN`（无麦克风模型 / 无 PCM 采集），
  仅代码级核对。
