# TabChess 0.7.1 在 Tab5 上 60 s 全黑帧归因（issue #485 补充复现）

- 日期：`2026-12-23`
- 结果：`REVIEW`（归因完成；命中已有 issue #485，只补证据评论，未重复开单、未改代码、未 push 模拟器仓库）
- 工作类型：`firmware_review_attribution`
- 问题来源：内部固件审查任务 `job-17228693f0fb`（lane=`SIM_PARTIAL`、status=`manual_review`、error_code=`E_NO_FRAME`）
- 源码版本：`m5agent/m5stack-esp-emulator @ 3266dad3a5a506ff530ff2752d913a9bff5560ca`（runtime commit 与 #485 已有复现相同；新增 BIN 的板级、串口与帧证据）
- 环境：macOS arm64；对既有审查任务证据目录做只读归因；Device Service esp32sim（`tab5`）；未使用真机

## 结论

这次失败**不是固件崩溃、镜像/分区解析或启动竞态**，而是模拟器 Tab5 ST7123 面板模型
未识别带 1 字节参数的 DCS 短写 `SLPOUT/DISPON`，面板一直停留在 sleep-in，抓帧被模型
强制清零：

- guest 已完整启动并进入应用：串口 14,576 B，包含 `TabChess 0.7.1 starting`、
  `M5Stack Tab5: Discovered board version 2 (LCD ST7123, Touch ST7123, FW 3)`、
  `st7123: version: 1.0.2`、`Display initialized with resolution 720x1280`、
  `ST7123: Touch panel create success`、`hal_audio: speaker ready`；
- 会话 60.36 s 内保持 `running`，11 次采样帧恒为 720x1280 纯黑 PNG（2,760 B，
  SHA-256 `740fc68976dfcbfa9cdb9e08de790a1395dfa9b97a587f9482c9137d975d9966`），
  与 #485 及后续复现的黑帧逐字节相同；
- QOM/device_state 的 `/machine/board/panel/controller` 为 `sleeping=true, on=true,
  scans=894, reads=0`；`panel.frames` 仍从 897 增至 4040（+3,143），说明 guest
  持续把帧送到面板路径，只是 `sleeping` 让 `display()` 输出全 0；
- 串口出现与 #485 相同的告警
  `W (1243) st7123: The 36h command has been used and will be overwritten by external
  initialization sequence`，确认走 esp-bsp 外部 ST7123 初始化表路径；
- 无 panic、无复位（`reset_count=0`，crash diagnostics `no_evidence`）；
- 触摸注入 `(360,640)` 被 ST7123 接收（2/2 acknowledged），QOM touch
  `press_seen=true, release_seen=true, x=360, y=640`，帧哈希不变（黑帧下的预期结果）。

结论覆盖层级：`virtual-device validation`（60 s 运行、抓帧、QOM/device_state、串口、
触摸注入）＋ `code-level verification`（runtime `3266dad3` 的 `esp32p4/src/tab5.rs`
精确命令匹配与 `visible()`/`display()` 清零逻辑，见 #485 及其后续复现）。

## 关键证据

- 固件：`TabChess` 0.7.1（Tab5，ESP32-P4NRW32），M5Burner 版本 ID
  `2135486160153776130`，BIN `tabchess_full.bin`，2,560,000 B，SHA-256
  `e0b42551f6f0c3589baaabeddb23d6e9ce94c0cd93b9533ece76f05a500387d6`。
- 归一化 16 MiB 虚拟 flash SHA-256
  `5f7858b46843175f0a090ec16139eebc075ae750449f34802ddc9f0fbaa2b2e8`；
  观察前后 flash 快照 `14ef35bec6804bfcaaa973c7e6c24112` →
  `a70b74db703c4b31a3262028f29f8e85`，`changed_bytes=0`。
- 镜像：bootloader、分区表、`ota_0`（`lichess_tab5` 0.7.1，IDF v5.5.7）valid，
  `ota_1` 为空；`storage` LittleFS 静态检查为 `INVALID`（-84），运行时 guest 自动格式化后
  挂载成功，未阻塞启动。
- 会话：`435632a01fa94c48906ccecb20187597`，esp32sim runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`，binary SHA-256
  `aa9274b8175f7053752f9112a653c6f0041353887ab48625002f6a8aa6fd1eef`，board
  `m5stack-tab5-auto`，未就绪转人工（`HTTP 408 ready_timeout`）。
- 查重：`gh issue list --search "TabChess OR lichess OR tabchess OR ST7123 OR SLPOUT OR
  E_NO_FRAME"` 只命中 #485 等同 ST7123 睡眠签名；判定同根因，仅在 #485 补充证据评论。

## 文件

- `report.md`：完整归因路径、失败阶段判定与边界
- `run.json`：结构化记录
- `evidence/summary.json`：脱敏后的任务、镜像、串口、帧、QOM、flash 与输入摘要
- `evidence/serial.log`：串口全文（14,576 B）
- `evidence/black-frame.png`：60 s 观察期内的黑帧原图（2,760 B）
- `evidence/emulator-failure.json`：审查服务产出的失败分类（`E_NO_FRAME`）
- `patches/`：不适用（未改模拟器代码）
- `code/`：不适用（无新增可重建工程）

## 未覆盖项

- 真机 Tab5 复验当前固件出屏与棋盘/触摸交互：`NOT RUN`。
- 修复 `sleeping` 后本版本 UI 实际显示内容：`NOT RUN`（当前抓帧在 `visible()` 判定处已被清零）。
- 模型修复与回归验收：`NOT RUN`（本次不修改模拟器代码、不 push、不关闭 issue）。
- BIN 内 ST7123 初始化表条目的逐字节定位：`NOT RUN`（本轮依据串口 36h 覆盖告警与同
  M5Stack Tab5/ST7123 v1.0.2 初始化日志判定，沿用 #485 已定位的 esp-bsp 路径）。
