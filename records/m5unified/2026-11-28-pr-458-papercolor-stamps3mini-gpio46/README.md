# M5Unified #458 评审：PaperColor 释放 GPIO46、StampS3Mini 恢复 GPIO46

- 日期：`2026-11-28`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/458 （作者 `ainyan03`）
- 源码版本：`m5stack/M5Unified` base `c280c64`，PR head `014beb2`；`m5stack/M5GFX` `0.3.0` @ `28d4794`
- 环境：本机 Device Service（`papercolor` / `stackchan`，均 `qemu`）；Arduino-ESP32 3.3.13，`arduino-cli` 1.6.0

## 结论

改动正确，未发现阻塞问题。PaperColor 在 `M5.begin()` 后不再把功放使能脚 GPIO46 推高，`Speaker.begin()` /
`tone()` 仍会拉高、`end()` 仍会拉低；StampS3Mini 的探测前拉高会被 `restore()` 撤销，回到 `M5.begin()` 前
的状态。结论覆盖到 virtual-device validation（寄存器/引脚层）加 code-level verification；实机
`hardware validation` 为 NOT RUN。

## 关键证据

- 构建或运行：PR / base 各 3 个变体，Arduino-ESP32 3.3.13，0 warning；PR CI 37/37 通过。
- 产物或部署：merged BIN SHA256 见 `evidence/firmware-sha256.txt`。
- 实机或服务执行：PaperColor（board 28）base 为 `EN=1 OUT=1 IN=1 OD=0`，PR 为
  `EN=1 OUT=1 IN=0 OD=1 PD=1`；StampS3Mini 强制回退（board 155）base 保留推挽高、PR 恢复预置上拉；
  StackChan 对照（board 27）`restore()` 前后一致。
- 日志、测量或协议：`evidence/*.log`；会话 ID 见 `run.json`。

## 文件

- `report.md`：完整报告（改动、覆盖、执行、限制、回滚）
- `run.json`：结构化记录
- `evidence/`：原始串口日志、摘要、SHA256
- `patches/0001-pr458.diff`：PR 完整 diff（对 base `c280c64` `git apply --check` 通过）
- `code/`：四个可重建 sketch（PaperColor、Mini 回退、旧顺序对照、StackChan 恢复对照）

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/458#issuecomment-7240771927
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。
- 公开记录：https://github.com/m5agent/agent-work-logs/commit/1bc9b3cb948f9c3dd53e1df6cf51d6f00a8bc9df

## 未覆盖项

- 实机功放/声学与 100 kΩ 下拉：NOT RUN。
- 真实 StampS3Mini / LGA56 封装探测：NOT RUN；板卡身份由 M5GFX 测试钩子强制构造。
- 回调内部瞬态：NOT RUN，只做了旧顺序的寄存器层重放。
- 软件复位后保存值为高输出的场景：NOT RUN。
- 其它 GPIO46 板卡的运行时回归：NOT RUN（代码路径未改）。
- 自定义 `pin_bck` 下 `Speaker.end()` 不再操作 GPIO45/46 的场景：NOT RUN。
