# M5Unified #475 CoreP4X 画面内触摸按钮支持复核报告

## 背景

- 来源：[m5stack/M5Unified#475](https://github.com/m5stack/M5Unified/pull/475)，作者
  `ainyan03`，标题 `M5CoreP4X: support on-screen touch buttons (BtnA/BtnB/BtnC)`，
  英文正文，2026-12-22T01:56:50Z 创建，复核时 `OPEN`、0 条评论、0 条 review。
- 目标：对 PR head `4fde1ce241340249f6a6e0b38871fb67d94f7628` 做只读复核，核对它解决
  [issue #472](https://github.com/m5stack/M5Unified/issues/472) 的源码缺口，并用本机虚拟
  CoreP4X 验证画面内触摸按钮行为。
- 约束：只读；不关闭 PR、不 push 上游、不改上游仓库；只发一条英文回复（条目语言为英文）。

## 根因与改动范围

- 在 PR base `c158d101641be815d1552ec26d59ac6b0a11d883` 上，`update()` 的触摸按钮 `switch`
  和 `setTouchButtonHeightByRatio()` 都缺少 `board_M5CoreP4X`；ESP32-P4 物理按钮分支也不包含
  CoreP4X，因此 CoreP4X 没有 BtnA/B/C 路径（与 #472 及 2026-12-21 复核一致）。
- PR 仅修改 `src/M5Unified.inl`（+8/-1）：
  1. `src/M5Unified.inl:3061-3064` 加入 `board_M5CoreP4X`，`tb_y = 480`，
     `tb_k = 409`（`65536*3/480 = 409.6`）。
  2. `src/M5Unified.inl:3436-3438` 加入 `board_M5CoreP4X`，`height = 480`。
  3. `src/M5Unified.inl:3069` 将 Tab5/StamP4XHub 注释修正为 `(65536*3/720)`，
     与已有值 `273` 一致。
- 未改默认值：`_touch_button_height` 仍为 0，只有调用 `setTouchButtonHeight()` 或
  `setTouchButtonHeightByRatio()` 后才启用触摸按钮区域。
- 影响面：CoreP4X 获得与 Paper / Tab5 相同的画面内触摸按钮行为；Tab5/StamP4XHub 仅有注释变化。

## 构建与执行环境

- 主机：macOS arm64。
- 工具链：`arduino-cli 1.6.0`，平台 `m5stack:esp32 3.3.10-a`，FQBN
  `m5stack:esp32:m5stack_corep4x`。
- 库：M5Unified PR head `4fde1ce241340249f6a6e0b38871fb67d94f7628`；M5GFX
  `08ccbbc7b92406ba467ebe4c7f6c83082bf7b763`。
- 虚拟设备：本机 Device Service，`device_id=corep4x`，`runtime=esp32sim`，
  board `m5stack-corep4x`，runtime commit `3266dad3a5a506ff530ff2752d913a9bff5560ca`，
  16 MiB Flash / 32 MiB PSRAM，480x480 ST7102 + CST3530，`peripheral_status=partial`。
- 源码一致性检查：`python3 .github/scripts/check_inl_sources.py --hub src/M5Unified.cpp
  --root src --macro M5UNIFIED_IMPLEMENTATION`，结果 `OK`。

## 执行过程与证据

### 1. 启用高度探针（`code/touchbtn.ino`）

流程：`M5.begin()` 后打印 `BOARD 31`、`DISP 480 x 480`、`TOUCH 1`；
调用 `setTouchButtonHeightByRatio(64)` 后打印 `BTNH`；在多个显示坐标注入 touch down/up
（`settle_seconds=0.2`），读取串口 `TP` / `BTN` 行。

- 构建：`evidence/build-pr475.log`，`Sketch uses 535940 bytes (17%)`，merged 镜像
  SHA-256 `7c311b75a0fa595ef557d1f58df525e65137aa2c937feb7ea986b1a9ed9bafe3`。
- 会话：`aa3ae20041fe40ab958ee8ecb88ae471`，启动串口显示 `BOARD 31` / `DISP 480 x 480` /
  `TOUCH 1` / `BTNH 120` / `READY`。
- 触摸结果（`evidence/touch-results.json`）：
  - 顶部 `(80,40)`、`(240,40)` 与中央 `(240,240)`：仅有 `TP`，无 `BTN` 变化。
  - 底部 `(240,400)`：`BTN A=0 B=1 C=0`，抬起后 `A=0 B=0 C=0`；`raw=(240,400)`，`disp=(239,400)`。
  - 底部 `(80,400)`：`BTN A=1 B=0 C=0`，抬起后 `A=0 B=0 C=0`；`raw=(80,400)`，`disp=(79,400)`。
  - 底部 `(400,400)`：`BTN A=0 B=0 C=1`，抬起后 `A=0 B=0 C=0`；`raw=(400,400)`，`disp=(400,400)`。
  - 结论：底部区域按 x 分到 A/B/C，抬起复位；raw y 朝显示下端增大。
- 取证后已停止会话（`DELETE ...?purge=0`），帧 `evidence/frame.png` 为 480x480 PNG
  （探测 sketch 不绘图，画面不作为视觉断言）。

### 2. 默认高度探针（`code/touchbtn_default.ino`）

流程：同一 sketch 去掉 `setTouchButtonHeightByRatio(64)` 调用，其余相同。

- 构建：`evidence/build-pr475-default.log`，`Sketch uses 535724 bytes (17%)`，merged 镜像
  SHA-256 `2fabb015c6e47e6df218f262f8cddb3322eacff57d6119a1bc5332b8164afb3a`。
- 会话：`bba5da3ebff84634801cfcf3b608de1e`，启动串口显示 `BTNH 0` / `READY`。
- 在底部 `(80,400)`、`(240,400)` 注入触摸只产生 `TP` 行，没有 `BTN A/B/C` 变化
  （`evidence/default-height.json`）。
- 结论：默认高度 0 时触摸按钮保持禁用，与 PR 正文描述一致。取证后已停止会话。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level | PASS | PR 只含 CoreP4X 两处分支和 Tab5 注释修正；与 #472 缺口一致；默认高度未改 |
| build | PASS | PR head 与默认高度探针均构建成功；`check_inl_sources.py` OK |
| flash / boot | PASS | 虚拟 CoreP4X 启动，串口出现 `BOARD 31` / `DISP 480 x 480` / `TOUCH 1` / `READY` |
| data_behavior | PASS | 启用高度后底部触摸按 x 触发 A/B/C 且抬起复位；默认高度 0 不触发；坐标方向与预期一致 |
| virtual-device | PASS | esp32sim corep4x profile 实测；见 `evidence/serial-full.txt` / `evidence/touch-results.json` |
| hardware | NOT RUN | 无实机 CoreP4X；未验证物理触摸方向与边界 |

## 验证边界与未覆盖项

- 未进行实机 CoreP4X 测试：物理触摸方向、面板装配方向、按钮边界和边缘触摸行为仍以硬件验证为准。
- 虚拟触摸由 CST3530 模型注入显示坐标；结论覆盖 M5Unified 的按钮映射逻辑与坐标方向，不代表
  实际触摸硬件的电气或机械特性。
- 未验证 PR 作者报告的所有 CI 矩阵（Arduino Build / ESP-IDF Build）；本记录只执行了本机
  CoreP4X Arduino 构建、源码一致性检查和虚拟设备运行。
- 未 push、未合并、未关闭 PR；PR 仍为 OPEN。

## 风险与回滚

- 复核为只读，未对上游仓库或 PR 分支做修改；本地虚拟会话均已停止并释放。
- 若后续需要补充证据，可复用 `code/touchbtn.ino` 与 `code/touchbtn_default.ino` 重建固件。
