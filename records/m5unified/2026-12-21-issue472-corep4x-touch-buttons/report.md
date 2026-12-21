# M5Unified #472 CoreP4X 画面内触摸按钮 (BtnA/BtnC) 支持报告

## 背景

- 来源：[m5stack/M5Unified#472](https://github.com/m5stack/M5Unified/issues/472)，
  作者 `GOB52`，2026-12-21T10:08:55Z 创建，状态 `OPEN`，无评论，日文正文。
- 诉求：CoreP4X 上 `M5.BtnA` / `M5.BtnB` / `M5.BtnC` 无响应，希望像 Paper / PaperS3 /
  Tab5 / Tab5X / StamP4XHub 一样支持画面下端触摸按钮；同时请求确认
  `rotation_offset = 2` 时 `getTouchPointRaw().y` 是否朝显示下端增大。
- 目标：核对作者指出的源码缺口，验证提议参数和坐标方向，并给出虚拟设备证据。

## 结论

- 状态：`PASS`（virtual-device validation + code-level verification）；实机 `NOT RUN`。
- 关键判断：
  1. 在 `f1a571f` 上，`src/M5Unified.inl:3037-3059` 的 `update()` 触摸按钮 `switch` 和
     `:3400-3425` 的 `setTouchButtonHeightByRatio()` 都没有 `board_M5CoreP4X`；
     ESP32-P4 物理按钮 `switch`（`:3335-3347`）也只处理 UnitPoEP4 / UnitPoEP4X。
     所以当前 CoreP4X 确实没有 BtnA/B/C 路径。
  2. 提议的 `tb_y = 480`、`tb_k = 409`（`65536*3/480 = 409.6`）和高度 `480` 正确。
     默认高度 0 时 `tb_y = 480`，而 raw.y 最大为 479，因此不设置高度时不响应，
     与 Paper / Tab5 的行为一致。
  3. `getTouchPointRaw().y` 朝显示下端增大。M5GFX `Panel_Device::convertRawXY()`
     （`Panel_Device.inl:503-525`）把面板内部旋转和触摸 `rotation_offset` 相加；
     CoreP4X 面板与触摸均为 `rotation_offset = 2`
     （`esp32p4_board_data.hpp:93/120`），默认旋转时 `r = 2 + 2 = 0 (mod 4)`，
     且面板为 480x480 方形，raw 与显示坐标轴一致。
  4. 作者指出的 Tab5 注释 `// (65536*3/540)` 与值 273 不符属实，273 = `floor(65536*3/720)`，
     应为 720。本地补丁已顺手修正。
- 改动范围：本地只读建立补丁 `patches/0001-add-corep4x-touch-buttons.patch` 用于验证，
  未 push 上游、未关闭 Issue。

## 证据

### 代码位置

- M5Unified `f1a571ffcd63816153c429d3d3711f63ff7e9334`
  - `src/M5Unified.inl:3037-3059`：`update()` 触摸按钮 `switch`，无 CoreP4X；第 3057 行
    Tab5 注释写 540。
  - `src/M5Unified.inl:3400-3425`：`setTouchButtonHeightByRatio()` 无 CoreP4X。
  - `src/M5Unified.inl:3335-3347`：ESP32-P4 物理按钮仅 UnitPoEP4 / UnitPoEP4X。
  - `src/M5Unified.hpp:813`：`_touch_button_height = 0`。
- M5GFX `08ccbbc7b92406ba467ebe4c7f6c83082bf7b763`
  - `src/board_detect/m5/generated/esp32p4_board_data.hpp:86-121`：
    面板 480x480 / `rotation_offset = 2`，触摸 0..479 / `rotation_offset = 2`。
  - `src/lgfx/v1/panel/Panel_Device.inl:503-525`：`convertRawXY()` 的旋转叠加逻辑。

### 构建与虚拟设备执行

- 工具链：arduino-cli 1.6.0，`m5stack:esp32@3.3.10-a`，FQBN
  `m5stack:esp32:m5stack_corep4x`。
- 库：M5Unified `f1a571f`；M5GFX `08ccbbc7`；探针 `code/touchbtn.ino`。
- 虚拟设备：本机 Device Service（内部测试端点，未公开），`device_id=corep4x`，
  `runtime=esp32sim`，board `m5stack-corep4x`，runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`，16 MiB Flash / 32 MiB PSRAM，
  480x480 ST7102 + CST3530。
- 探针流程：`M5.begin()` 后打印 BOARD 31、DISP 480x480、TOUCH 1；
  调用 `setTouchButtonHeightByRatio(64)` 并打印 `getTouchButtonHeight()`；
  在显示坐标注入 touch down/up（top-left 80,40；top-mid 240,40；center 240,240；
  bottom-mid 240,400；bottom-left 80,400；bottom-right 400,400），
  读取串口 `TP` / `BTN` 行。

### 修正前（M5Unified f1a571f 原样）

- `BTNH 0`：`setTouchButtonHeightByRatio(64)` 没有为 CoreP4X 设置高度，保持 0。
- 所有注入点均无 `BTN` 状态变化（`BTN A=0 B=0 C=0` 仅初始化输出）。
- 触摸坐标正常：`raw=(80,40) disp=(80,40)`、`raw=(80,400) disp=(79,400)`、
  `raw=(400,400) disp=(400,400)`。
- 16 MiB merged 镜像 SHA-256
  `ffeb4580d09e673833edec8727b428a92bc43180af7b80827dbb21222c13adbd`；
  session `9fd34659b88d4a82930a33a2c80c5804`。

### 修正后（本地应用补丁）

- `BTNH 120`：`480 * 64 / 255 = 120`。
- 上部 y=40 与中央 y=240 注入时无 `BTN` 变化；底部 y=400 触发：
  - x=80 → `BTN A=1 B=0 C=0`，抬起后 `BTN A=0 B=0 C=0`
  - x=240 → `BTN A=0 B=1 C=0`，抬起后 `BTN A=0 B=0 C=0`
  - x=400 → `BTN A=0 B=0 C=1`，抬起后 `BTN A=0 B=0 C=0`
- 同时记录 `raw=(240,400) disp=(239,400)`，确认 raw.y 朝下端增大。
- 16 MiB merged 镜像 SHA-256
  `4108330a2b9cbc6b89b0076f4f26550ba389d0322e227f9d9481a108911d7e13`；
  session `4e7ec244d0ee405abbbd24962989bd95`。
- framebuffer 480x480 全黑 `nonblack_pixels=0`（探针不绘图，属预期）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level | PASS | `f1a571f` 三个缺口、`rotation_offset` 与 `convertRawXY()` 组合、Tab5 注释核对 |
| build | PASS | 修正前/后 sketch 均成功构建 16 MiB merged 镜像 |
| flash / boot | PASS | 虚拟 CoreP4X 启动，串口出现 BOARD 31 / DISP 480x480 / TOUCH 1 / READY |
| data_behavior | PASS | 修正后底部触摸按 x 触发 A/B/C，上部/中央不触发，抬起复位 |
| virtual-device | PASS | esp32sim corep4x profile 实测，见 `evidence/pre-serial.txt` / `evidence/post-serial.txt` |
| hardware | NOT RUN | 无实机 CoreP4X；未验证物理触摸方向与边界 |

## 验证边界

- 虚拟 CoreP4X 的 CST3530 触摸模型用于注入显示坐标；坐标方向同时由 M5GFX
  源码与板级规格推导，但实机面板装配方向仍以硬件验证为准。
- 默认高度 0 时不响应由代码逻辑确认（`tb_y=480`，raw.y 最大 479），未单独构建
  默认高度版本运行。
- 未修改 M5Unified 上游，未 push，未关闭 Issue；回复只说明核对结果与本地验证。

## 风险与回滚

- 本轮只读诊断，本地补丁只用于虚拟设备验证；虚拟会话取证后已停止并释放。
- 若上游需要，可直接复用 `patches/0001-add-corep4x-touch-buttons.patch`。
