# StackChan #143 Pomodoro 提示音修复复验

- 日期：`2026-12-03`
- 结果：`PASS`
- 工作类型：`pr_review`
- 问题来源：[m5stack/StackChan#143](https://github.com/m5stack/StackChan/pull/143)（作者 gianpaj，只读复验）
- 源码版本：`5fe6777df33ce93b10711646e7b5f7b53df83da5`（PR head，包含 `e8abcc4` 提示音修复、`d25af41` assets 依赖、`5fe6777` 跳过不计数），base `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`
- 环境：macOS arm64；ESP-IDF v6.1；本机 Device Service 的 `stackchan` profile（esp32sim，ESP32-S3，16 MiB Flash，ILI9342 320x240，BMI270 已建模）

## 结论

上一轮报告的「相位结束提示音 → `LoadProhibited` 重启」在 `5fe6777` 上不再复现。按原复现步骤
（开始 → 跳过工作相 → 关回启动器 → 等短休归零），提示音在启动器阶段正常走完 codec 播放流程：
`[POMODORO] phase chime` 后 `AudioCodec: Audio codec started`、I2S TX `24000 Hz` 单声道、
`Set output enable to true` → `false` 持续 720 ms，没有 panic，串口继续运行，会话保持 `running`。
前台再跑一轮短休也在相位结束时正常播放，无重启。

作者列出的四个小项也逐项核对：assets 增量重建（`d25af41`）、跳过工作相不再计点（`5fe6777`）
在现有构建树/虚拟设备上成立；手势窗口的「按 100 ms 采样上取整」与代码常量一致（`kHoldMs=350`
→ 实际约 400 ms），属于设计取舍；Ogg 数组已删除，固件改为用 `render_phase_chime()` 在
codec 输出率（24 kHz）现场生成 PCM。

验收层级：`build` + `virtual-device validation`。没有实机、没有声学采集。

## 关键证据

- 构建：ESP-IDF v6.1，app `3,791,120 B`（`0x39d910`），assets `2,455,981` B，无新增告警；宿主测试
  `2/2` 通过（`motion_math_test`、`pomodoro_test`）。16 MiB 合并镜像 SHA256
  `c4808f90caee14b3a8136bce99211c3ea8f3d925fa7de01cee4dad90c5b75b15`。
- 虚拟设备：`[POMODORO] on create`，启动器 188x150 番茄卡片带图标；工作相 24:58 点击开始 →
  左倾 `skip` → `Break 04:59`，四颗点全灰（跳过不计轮次）；关回启动器后短休继续倒计时。
- 提示音（后台，原复现路径）：guest `366.003 s` 打印 `phase chime`；`365.967 s` codec
  `Start()` 初始化（ES7210/ES8311、I2S TX 24000 Hz MONO），`366.237 s` 输出使能、
  `366.957 s` 关闭，共 720 ms；无 `Guru Meditation`、无 `speaker busy`，串口继续到 450 s，
  会话 `running`。重开应用显示下一工作相 23:18，说明跨相位计时和提示音都正常。
- 提示音（前台）：再跳过工作相进短休 04:59，保持应用在前台直到归零，同样完成 710 ms codec
  输出、无 panic，随后进入下一工作相。
- assets 增量构建：在已有 build 目录 `touch` `icon_pomodoro.bin` 后执行 `idf.py build`，
  `build_default_assets.py` 重新运行（`Processed 19 extra files`），`generated_assets.bin`
  时间戳更新为 `03:45:57`，无需删除旧产物。
- `crash-diagnostics.json`（会话证据）：`panic: null`、`panic_count: 0`、
  `task_watchdog_reports: 0`、`reboot_requests: 0`，只有两条 `POWERON` reset report。
- 重复播放时：第二次及以后的 `Start()` 会打印一次非致命
  `E i2s_common: i2s_channel_disable ... not enabled yet`（codec 重开路径），随后输出仍正常完成
  710 ms，无 panic。
- Ogg：`pomodoro_chime_ogg.inc` 已删除，仓库内无 `phase_chime_ogg` 引用；24 kHz 下
  BreakDone 渲染长度 0.726 s，与观测到的 720 ms 使能窗口一致。

## 文件

- `report.md`：完整报告（复验流程、逐项判定、串口摘录、边界）
- `run.json`：结构化记录
- `evidence/`：虚拟设备截图 `01`–`19`、`frames.sha256`、串口去重全文、构建/测试摘要

## 未覆盖项

- 实机 StackChan/CoreS3：`NOT RUN`（本轮无实机）。
- 提示音可听性、音量、音色与扬声器声学：`NOT RUN`；该 profile 不提供扬声器 PCM 采集，
  只能证明 PCM 被写入 codec 并按时长输出，不能证明实际发声质量。
- 伺服摇头、12 颗 RGB 灯、短休 8° 偏摆：`NOT RUN`（虚拟设备不建模机械与灯效）。
- 完整 25/5/15 周期与长休三段音：`NOT RUN`；「跳过第四轮工作相不进入长休」只在宿主测试覆盖。
- AI 语音服务占用扬声器时提示音被丢弃的路径：`NOT RUN`。
- 作者所述「CoreS3 实机同样有该 bug」：无法在本机核实，仅作为作者陈述引用。
