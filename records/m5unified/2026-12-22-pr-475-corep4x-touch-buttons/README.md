# M5Unified #475 CoreP4X 画面内触摸按钮支持复核

- 日期：`2026-12-22`
- 结果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/475（作者 `ainyan03`，英文，复核开始时 OPEN、0 条评论/0 条 review）
- 源码版本：`m5stack/M5Unified` PR head `4fde1ce241340249f6a6e0b38871fb67d94f7628`，base/develop `c158d101641be815d1552ec26d59ac6b0a11d883`；配套 `m5stack/M5GFX` `08ccbbc7b92406ba467ebe4c7f6c83082bf7b763`
- 关联：https://github.com/m5stack/M5Unified/issues/472（GOB52 提出的 CoreP4X 触摸按钮请求）
- 环境：macOS arm64；`arduino-cli 1.6.0`，`m5stack:esp32 3.3.10-a`；本机 Device Service 实时列表包含 `corep4x`（`partial/display`、`esp32sim`、480x480 ST7102 + CST3530）

## 结论

未发现阻塞问题。PR 只修改 `src/M5Unified.inl`（+8/-1），在 `update()` 的触摸按钮 `switch` 与 `setTouchButtonHeightByRatio()` 中加入 `board_M5CoreP4X`（`tb_y = 480`、`tb_k = 409`、`height = 480`），并修正 Tab5/StamP4XHub 注释 `65536*3/540` → `65536*3/720`，与 #472 的源码缺口和提议参数一致。

在虚拟 CoreP4X 上以 PR head 构建并运行探针：`getTouchButtonHeight()` 随 `setTouchButtonHeightByRatio(64)` 为 120；顶部与中央触摸不触发按钮；底部 y=400 按 x=80/240/400 分别触发 BtnA/BtnB/BtnC，抬起复位；`raw.y` 朝画面下端增大。另用不调用高度设置函数的固件确认默认 `BTNH 0`：底部触摸只产生 `TP`，不触发按钮，与 PR 描述一致。

## 关键证据

- 构建：`evidence/build-pr475.log`、`evidence/build-pr475-default.log`。FQBN `m5stack:esp32:m5stack_corep4x`，PR head 构建通过（535940 B / 17%）。
- 源码一致性：`evidence/source-check.txt`，`check_inl_sources.py` 输出 `39 files included directly, 40 reachable, 40 *.inl under src; OK`。
- 虚拟设备：`evidence/serial-full.txt`、`evidence/touch-results.json`、`evidence/default-height.json`。虚拟 CoreP4X（`device_id=corep4x`，`runtime=esp32sim`，480x480，touch CST3530）实测。
- 固件哈希：启用高度探针 merged SHA-256 `7c311b75a0fa595ef557d1f58df525e65137aa2c937feb7ea986b1a9ed9bafe3`；默认高度探针 merged SHA-256 `2fabb015c6e47e6df218f262f8cddb3322eacff57d6119a1bc5332b8164afb3a`。
- 设备 profile 与运行时：`evidence/device-profile-summary.json`、`evidence/session-summary-selected.json`。
- 代码位置：`src/M5Unified.inl:3061-3070`（`update()` 触摸按钮 switch）与 `:3436-3438`（`setTouchButtonHeightByRatio()`）。
- 帧：`evidence/frame.png`（480x480 PNG；探针不绘图，画面不作为 UI 断言）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建日志、源码检查、设备 profile、会话摘要、串口、触摸结果、帧
- `code/touchbtn.ino`：启用高度探针
- `code/touchbtn_default.ino`：默认高度探针

## 未覆盖项

- `hardware validation`：NOT RUN。未使用实机 CoreP4X；物理触摸方向、面板装配方向、按钮区域边界与边缘行为未测量。
- 虚拟触摸使用 esp32sim 的 CST3530 模型注入显示坐标；结论覆盖 M5Unified 按钮映射与坐标方向，不覆盖实际触摸硬件电气/机械特性。
- 未 push 上游、未合并 PR；PR 保持 OPEN。
