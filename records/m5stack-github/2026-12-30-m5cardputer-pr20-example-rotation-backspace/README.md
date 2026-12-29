# m5stack/M5Cardputer PR #20：示例旋转适配 M5GFX 0.3 与 Fn 层后的 Backspace

- 日期：`2026-12-30`
- 结果：`PARTIAL`（partial verification：virtual-device validation + partial host-level build + code-level verification；physical hardware NOT RUN；主审查任务超时，未全部完成，剩余部分需人工继续）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Cardputer/pull/20（作者 socaseinpoint，OPEN，MERGEABLE/CLEAN，此前无评论、无 review）
- 源码版本：base `master` @ `3723771759bd9f329b12aa5a889cba6d36917683`；PR head @ `c25611147f116e058e60fb0cda122d1c73b0c651`
- 环境：macOS；`arduino-cli` 1.6.0；`m5stack:esp32` 3.3.10-a；M5GFX/M5Unified 0.3.2（另测 M5GFX 0.2.36 + M5Unified 0.2.29、M5GFX 0.2.10 + M5Unified 0.2.8）；本地 esp32sim 虚拟设备 `cardputer`（partial/display）与 `cardputer-adv`（simulated/display）；M5Cardputer PR head、tag `1.1.1`、tag `1.2.0`

## 结论

已完成部分验证：两类示例修复的方向与已测行为一致，改动仅限 `examples/`（12 个文件，+4/-15），未触及库源码。本次主审查任务因时限超时未全部完成，下方「未覆盖项」列出 NOT RUN / 未完成项，剩余部分需人工继续。

1. **旋转**：在虚拟 Cardputer（`board=14`）与 Cardputer-ADV（`board=24`）上，用 M5GFX 0.3.2 运行同一探针：删除 `setRotation(1)` 后（PR head）默认 `rotation=0`、逻辑尺寸 240×135；保留旧调用（base）时 `rotation=1`、135×240 竖屏，复现了 bug。用 M5GFX 0.2.36 与 0.2.10 运行：不调用 `setRotation` 仍默认 `rotation=1`、240×135，与旧示例一致，因此删除调用对旧版 M5GFX 也安全（0.2.10 是 M5Unified 0.2.8 所要求的最低 M5GFX）。
2. **Backspace**：在虚拟 Cardputer/Cardputer-ADV 上通过真实 `Keyboard.cpp` 路径注入 `a`、`b`、Backspace、Fn+Backspace。PR head 的 `status.backspace` 逻辑在单独 Backspace 后把 `ab` 变成 `a`，Fn+Backspace 仅置 `del`；base 的 `status.del` 逻辑在单独 Backspace 后仍为 `ab`，只有 Fn+Backspace 删除。`mic_wav_record` 保留 `status.del` 仅用于 SD 文件删除，语义合理。
3. **版本问题**：tag `1.2.0` 指向 #15 的合并提交，但 `library.json` 与 `library.properties` 仍写 `1.1.1`，master 同样仍是 `1.1.1`；Arduino Library Manager 只列出到 `1.1.1`（`arduino-cli lib search M5Cardputer`）。PR head 的 `inputText` 用 tag `1.1.1` 编译失败（`Keyboard_Class::KeysState has no member named 'backspace'`），用 tag `1.2.0` 编译通过。因此该示例改动依赖 #15 的 `backspace` 字段，发布前需修正版本元数据；放在本 PR 还是单独 release 提交由维护者决定。

## 关键证据

- 变更范围：仅 `examples/` 12 个文件；11 个示例删除 `setRotation(1)`；`inputText.ino:53`、`ReplView.cpp:156`、`SSHClient.ino:141,234` 改为 `status.backspace`；`mic_wav_record.ino:236` 保留 `status.del`。
- 键盘 API 位置：`src/utility/Keyboard/Keyboard.cpp:169-170`（Fn 层 `KEY_DELETE` → `status.del`）、`:253-254`（普通 `KEY_BACKSPACE` → `status.backspace`）；`Keyboard.h` 同时定义两个字段；tag `1.1.1` 只有 `del`。
- 旋转运行时：`evidence/serial-cardputer-rot_*.log`、`evidence/serial-cardputer-adv-rot_*.log`；两种板卡在 M5GFX 0.3.2 下 PR head 均为 `rotation=0, 240x135`，base 为 `rotation=1, 135x240`；0.2.36/0.2.10 无 `setRotation` 仍为 `rotation=1, 240x135`。帧缓冲截图见 `evidence/frames/`。
- Backspace 运行时：`evidence/serial-cardputer-bs_*.log`、`evidence/serial-cardputer-adv-bs_*.log`；head 单独 Backspace 后 `text=a`，base 仍为 `ab`。
- 构建（部分完成）：`m5stack:esp32:m5stack_cardputer` 下 PR head 示例使用 M5GFX/M5Unified 0.3.2 编译，已确认 7/12 通过（SSHClient、button、buzzer、inputText、REPL、ir_nec、multiPress）；其余 5 个（singlePress、usbKeyboard、mic、mic_wav_record、sdcard）因超时未完成构建，`NOT RUN`；兼容性验证 `inputText` 在 tag `1.1.1` 失败、tag `1.2.0` 通过；结果见 `evidence/compile-summary.txt`。
- 代码与元数据核对：`evidence/code-scan.txt`；探针源码：`code/rotation.ino`、`code/backspace.ino`；镜像哈希与元数据：`evidence/probe-binary-sha256.txt`、`evidence/probe-meta.json`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：串口日志、帧截图、编译摘要、代码/元数据扫描、探针元数据
- `code/`：可重建的旋转与 Backspace 探针 sketch
- `patches/`：不适用（只读评审，未修改上游）

## 未覆盖项

- 进度：本次主审查任务在时限内超时，未全部完成；以下 `NOT RUN` / 未完成项需人工继续。
- 构建未完成：12 个改动示例中只确认 7 个在 `m5stack:esp32:m5stack_cardputer` + M5GFX/M5Unified 0.3.2 下编译通过，`singlePress`、`usbKeyboard`、`mic`、`mic_wav_record`、`sdcard` 尚未构建；作者自述的 `m5stack-stamps3` 12/12 构建未重复验证。
- 物理 Cardputer / Cardputer-ADV 实机：`NOT RUN`。虚拟设备只覆盖逻辑显示尺寸/旋转、键盘事件和串口输出，不代表实体面板方向、键盘矩阵电气时序或 SD 卡物理删除。
- `SSHClient`、`REPL`、`inputText` 三个示例的完整 UI/网络/REPL 功能未逐个运行；虚拟设备探针复用真实键盘驱动与相同的 `status.backspace`/`status.del` 判定逻辑。
- 其余仅删除 `setRotation(1)` 的示例未全部逐个在虚拟设备运行；作者自述 12 个示例在 `m5stack-stamps3` 上以 M5GFX/M5Unified 0.3.2 通过，本次未重复 `stamps3` 目标构建。
- 版本元数据是否在本 PR 内修正及具体新版本号属于维护者决策。
