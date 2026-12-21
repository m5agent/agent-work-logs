# M5Unified #472 CoreP4X 画面内触摸按钮 (BtnA/BtnC) 支持

- 日期：`2026-12-21`
- 结果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#472](https://github.com/m5stack/M5Unified/issues/472)
- 源码版本：`m5stack/M5Unified@f1a571ffcd63816153c429d3d3711f63ff7e9334`（develop）；
  `m5stack/M5GFX@08ccbbc7b92406ba467ebe4c7f6c83082bf7b763`（develop）
- 环境：macOS arm64；arduino-cli 1.6.0；`m5stack:esp32@3.3.10-a`；esp32sim 虚拟 CoreP4X
  （16 MiB Flash / 32 MiB PSRAM，480x480 ST7102 + CST3530）

## 结论

作者指出的缺口与提议参数正确：`update()` 的触摸按钮 `switch`、`setTouchButtonHeightByRatio()`
和 ESP32-P4 物理按钮 `switch` 都缺少 `board_M5CoreP4X`。本地按提议加入
`tb_y = 480`、`tb_k = 409`、高度 `480` 后，虚拟 CoreP4X 上 `setTouchButtonHeightByRatio(64)`
得到高度 120；上部/中央触摸不触发按钮，底部 y=400 触摸 x=80/240/400 分别触发
BtnA/BtnB/BtnC，抬起复位。

`getTouchPointRaw().y` 朝显示下端增大：CoreP4X 面板与触摸均为 `rotation_offset = 2`，
M5GFX `convertRawXY()` 在默认旋转下得到 `r = 2 + 2 = 0`，480x480 方形面板上 raw 与显示
坐标轴一致；虚拟注入 `raw=(240,400) disp=(239,400)` 与 `raw=(80,40) disp=(80,40)` 印证。
Tab5 注释 `// (65536*3/540)` 与 273 不符，应为 720，本地补丁一并修正。

## 关键证据

- 代码位置：`M5Unified.inl:3037-3059`、`:3400-3425`、`:3335-3347`；
  M5GFX `esp32p4_board_data.hpp:93/120`、`Panel_Device.inl:503-525`。
- 构建验证：修正前 merged SHA-256 `ffeb4580…22c13adbd`，修正后 merged SHA-256
  `4108330a…8911d7e13`，均由 `m5stack:esp32:m5stack_corep4x` 构建。
- 虚拟设备执行：esp32sim corep4x profile；修正前 `BTNH 0` 且无 `BTN` 变化；
  修正后 `BTNH 120`，底部 A/B/C 按 x 触发并复位（见 `evidence/post-serial.txt`）。
- 脱敏：记录不含内网端点、本地路径或设备唯一标识；会话摘要仅保留公开可追溯字段。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `code/touchbtn.ino`：最小触摸按钮探针 sketch
- `patches/0001-add-corep4x-touch-buttons.patch`：对 `f1a571f` 的本地验证补丁
- `evidence/pre-serial.txt`、`evidence/post-serial.txt`：虚拟 CoreP4X 串口日志
- `evidence/pre-results.json`、`evidence/post-results.json`：注入点与串口标记对照
- `evidence/pre-session-summary.json`、`evidence/post-session-summary.json`：会话摘要
- `evidence/issue-thread.md`：条目元数据与作者诉求
- `evidence/source-facts.txt`：源码事实摘录
- `evidence/builds.txt`：工具链、命令、产物哈希
- `evidence/reply.md`：已发布的 GitHub 回复原文

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/472#issuecomment-7908984231>（1 条，日文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `7bec4b373660f1a6d78e1bd0fd8003fb8dfd0fec`；回复原文见 `evidence/reply.md`

## 未覆盖项

- 实机 CoreP4X 触摸方向、边界与物理装配：`NOT RUN`。
- 默认高度 0 不响应：由源码逻辑确认（`tb_y=480`，raw.y 最大 479），未单独构建运行。
- M5Unified 上游合并与最终实现：`NOT RUN`（本轮只在本地验证补丁）。
