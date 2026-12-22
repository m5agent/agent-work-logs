# TabChess 0.7.1 在 Tab5 上 60 s 全黑帧归因报告

## 背景

固件审查任务 `job-17228693f0fb`（Tab5，lane=`SIM_PARTIAL`，status=`manual_review`，
error_code=`E_NO_FRAME`）静态检查通过，但模拟器 60 s 观察窗未产生有效非黑帧，已提交
Burner（`afterStatus=PENDING`）。目标是判断失败是否落在模拟器侧，并在确认同根因时只向
已有 issue 补证据，不重复开单。

## 失败阶段定位

1. **镜像与分区解析**：16 MiB 归一化镜像（SHA-256
   `5f7858b4…`）bootloader、分区表、`ota_0` 均 valid；`ota_1` 为空；分区表止于 16 MiB。
   串口 bootloader 正常加载 `ota_0` 并运行至应用。LittleFS 静态检查 `INVALID` 属首次启动
   未格式化，guest 运行 1.44 s 时自动格式化并挂载成功。排除镜像解析/分区失败。
2. **固件崩溃与启动竞态**：`reset_count=0`，crash diagnostics `status=no_evidence`，
   panic 计数 0、重启请求 0、无 core dump；串口显示 LVGL、显示、触摸、音频、电源、Wi-Fi
   网络检查全部走到应用初始化末尾；之后每 10 s 稳定输出 `hal_power` 电量日志直到 72 s。
   排除固件崩溃、复位循环和启动竞态。
3. **QEMU/后端断言**：runtime 为 esp32sim，无 host 断言或 illegal instruction 标记。
4. **帧导出与面板状态**：11 次采样帧恒为 720x1280 纯黑 PNG（2,760 B，SHA-256
   `740fc689…`）；面板仍在收帧（`panel.frames` 897 → 4040，`panel.version` 最后为 9），
   但 `/machine/board/panel/controller` 为 `sleeping=true, on=true, scans=894, reads=0`。
   抓帧在模型 `display()` 的 visible 判定处被强制清零。
5. **根因**：串口出现
   `W (1243) st7123: The 36h command has been used and will be overwritten by external
   initialization sequence`，表明使用 esp-bsp Tab5 ST7123 外部初始化表；该初始化序列的
   `SLPOUT (0x11)`/`DISPON (0x29)` 以 `DT=0x15`、负载 `[cmd, 0x00]` 发出。模型
   `dsi_write()` 只精确匹配裸 `[0x01]/[0x10]/[0x11]/[0x28]/[0x29]`，导致 `sleeping`
   保持初值 `true`；随后一次裸 `[0x29]` 只把 `on` 置 true。这与 #485 已定位并多次复现的
   模型缺口完全一致，本轮 runtime commit 同为 `3266dad3a5a506ff530ff2752d913a9bff5560ca`。

## 证据摘要

- 固件身份：`tabchess_full.bin`，2,560,000 B，SHA-256
  `e0b42551f6f0c3589baaabeddb23d6e9ce94c0cd93b9533ece76f05a500387d6`；app descriptor
  `lichess_tab5` 0.7.1 / ESP-IDF v5.5.7。
- 运行环境：esp32sim runtime commit `3266dad3…`，binary SHA-256 `aa9274b8…`，ROM
  SHA-256 `948f2c7d…`，board `m5stack-tab5-auto`，16 MiB flash / 32 MiB PSRAM。
- 观察窗：60.36 s，11 次采样，final state `running`；ready 超时 `HTTP 408 ready_timeout`。
- 串口全文 14,576 B（SHA-256 `b1b35f67…`），关键行见 `README.md` 与 `evidence/summary.json`。
- QOM diff：`panel.frames`、RTC 寄存器、触摸 `x/y/press_seen/release_seen`、soc
  `cycle/instructions/interrupts/exceptions` 变化，无设备增删。
- flash diff：`changed_bytes=0`（16 MiB 前后快照内容 SHA-256 均为
  `7003feae…`）。
- 输入探针：touch `(360,640)` accepted=1、changed=0；controller 报告 2/2 acknowledged；
  semantic verification `NOT RUN`。

## 查重与处置

在 `m5agent/m5stack-esp-emulator` 以 `TabChess`、`lichess`、`tabchess`、`ST7123`、
`SLPOUT`、`E_NO_FRAME` 搜索，命中的同签名 issue 为 #485（同 ST7123 带参 DCS 短写被忽略、
`sleeping=true/on=true`、黑帧 SHA `740fc689…`）。按查重规则不另开新 issue，在 #485 下
补充 TabChess 0.7.1 证据评论；未修改模拟器代码、未 push、未关闭 issue。

## 未覆盖与风险

- 未在真实 Tab5 上复跑当前固件，实机棋盘 UI 与触摸交互未验证。
- 修复 `sleeping` 后，本版本 UI 的 PPA/DSI 实际输出内容未单独核对。
- 未修复模型、未做回归；其他 Tab5 固件未回归。
- 本次只读归因未重新做 BIN 内初始化表字节定位，沿用 #485 的 esp-bsp 路径结论。
