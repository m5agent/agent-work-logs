# m5stack/m5stack-linux-dtoverlays #21 后续：v4 修正补丁复核与证据包可达性

- 日期：`2026-12-04`
- 结果：`PARTIAL`（修正补丁的源码态可独立复现；新证据包 404，`0003`、补丁哈希、W=1 与重建日志未能核验）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21 ，作者 OyczE 的第五轮评论 [7389159517](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7389159517)（2026-12-03T19:06:20Z）
- 源码版本：`m5stack/m5stack-linux-dtoverlays` @ `4f7aeee9fc103ebb03d22cac476bb191ecfb321e`；`modules/m5ioe1-1.0/m5ioe1.c` sha256 `31205081717c4051808458a37149ec26f99a1f12bb3cb187cef6dc178977f9b3`（与 `main` 同一份）
- 环境：macOS arm64；无 CardputerZero 实机；Device Service `cardputer-zero` 为 `supported=false / creatable=false / backend_ready=false`（独立 Linux 后端），无虚拟设备通道；无 Linux 6.18 内核头，未做内核构建

## 结论

1. 修正补丁要解决的两个问题本轮得到确认：重新生成带 context 的 hunk 后，`git apply`
   把 `M5IOE1_VREF_CHANNEL` 宏正确落在 `:837`，不再追加到 `:1457`；上一轮的
   “宏被 relocate + 编译失败”缺陷已消除。
2. 作者声称的 `source_after_issue21_patch_sha256=2c3e9b43…` 可以独立复现：它等于保留
   v3 补丁（`7aa3c670…`）应用结果 `6c561f7a…` 仅移动一处空行（宏块前后），属纯空白
   差异，不改变代码语义。以该状态重生成的 `-U3` 补丁可被 `git apply` 干净应用。
3. 新评论里的模块 identity（`4c5cfc60…`、`adef000a…`、`51DFC51C…`）与 2026-12-03
   保留归档的构建日志一致，provenance 叙事（`2c3e9b43` + `0003` = `c95cb713`）自洽。
4. **新证据包不可达**：`files/35829779/…zip` 多次请求均 404，而同 thread 更早三个附件
   仍可下载（control 归档 sha256 `3be06bd4…` 复算一致）。因此 `patch_sha256=4b325417…`、
   补丁 `From:` 身份、`0003` 内容、`2c3e9b43 + 0003 = c95cb713`、W=1 日志与
   “逐字节重建”均无法核验，需作者重传附件。
5. 上一轮遗留的 3329 mV 反推说明和 lockdep 两轮不可比说明已补齐，无进一步问题。

## 关键证据

- `evidence/archive-access.txt`：新附件 404、旧附件 302/200 的对照，排除本机网络问题
- `evidence/hash-repro.txt`：`3120508…` → `6c561f7a…` → `2c3e9b43…`、空白行 diff、
  anchored 补丁的 `git apply` 结果（宏落 `:837`）
- `evidence/git-apply-defect.txt`：superseded 补丁仍把宏放到 `:1457`（`5515fdc1…`）
- `evidence/retained-v3-crosscheck.txt`：保留 v3 构建日志与新评论哈希的对应
- `patches/0002-m5ioe1-iio-share-parent-state.patch`：保留的 v3 补丁原件（`7aa3c670…`）
- `patches/0002-corrected-reconstructed.patch`：由 `2c3e9b43…` 重生成的 anchored 补丁
  （`fbf96e32…`，非作者附件 `4b325417…`）
- `code/repro.sh`：一键复现

## 未覆盖项

- 新证据包 `ed366366…` 未取得：内部 per-file hash、`0003`、补丁头身份、W=1 日志、
  重建产物与 lockdep 原始记录均未核验。
- `0003` 是否只改 PWM、是否顺带移动 `m5ioe1.c` 约 10 行，无法从缺失归档验证。
- 内核构建、`W=1`、lockdep、实机首读均为 `NOT RUN`；作者硬件结论为审阅而非复现。
- 未 push 上游、未关闭 issue、未改动他人仓库。
