# m5stack-linux-dtoverlays #21：v4 修正补丁与证据包可达性复核

- 日期：`2026-12-04`（UTC 复核时间 `2026-12-03T19:06Z`–`19:12Z`）
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21 ，作者 OyczE 的第五轮评论 [7389159517](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7389159517)（2026-12-03T19:06:20Z）
- 源码版本：`m5stack/m5stack-linux-dtoverlays` @ `4f7aeee9fc103ebb03d22cac476bb191ecfb321e`（作者 pin 的 upstream commit）；`modules/m5ioe1-1.0/m5ioe1.c` 1452 行，sha256 `31205081717c4051808458a37149ec26f99a1f12bb3cb187cef6dc178977f9b3`，与 `main`（`a3fd3e8`）同一份文件
- 环境：macOS arm64；无 CardputerZero 实机；Device Service `cardputer-zero` 为 `supported=false / creatable=false / backend_ready=false`（"CardputerZero uses a separate Linux backend"），ARM64 内核模块无虚拟设备通道；无 Linux 6.18 内核头文件；未做内核构建

## 背景

上一轮（v3，评论 7373871872）我提出两个待办：

1. hunk 4 无 context，`git apply` 会把 `M5IOE1_VREF_CHANNEL` 宏追加到文件末尾（`:1457`），产物编译失败；
2. 构建 provenance 对不上：构建日志的 `patched_build_source_sha256=c95cb713…`，而 pin 提交 + v3 补丁得到 `6c561f7a…`，构建树在补丁外还有约 10 行本地改动。

作者本轮评论给出：

- 重新生成的 v3 补丁：`patch_sha256=4b32541717f291e8545c8b6ed9542bf22d1e55483729500702319f371fa80f2c`；
- 构建源差异的解释：`upstream + 0002（IIO parent-state）+ 0003（PWM hold inactive level）= c95cb713…`；
- 修正后的源码态 `source_after_issue21_patch_sha256=2c3e9b43…`；
- 重建模块 `output_ko_sha256=4c5cfc60…`，声称与旧模块逐字节一致；
- 新证据包 `m5ioe1-issue21-v3-corrected-20261203.zip`（`bytes=103706`、`sha256=ed366366…`）。

## 结论

1. **修正后的补丁源码态可以在不依赖新证据包的情况下复现。** 用保留的 v3 补丁
   （`7aa3c670…`）在 `4f7aeee9` 上按原意应用得到 `6c561f7a…`；把它与作者声称的
   `2c3e9b43…` 对比，差异只有一处：`#define M5IOE1_VREF_CHANNEL` 前的空行位置
   （空行从宏块之后移到宏块之前），其余内容逐字节相同。以该状态重新生成
   `git diff -U3` 补丁（4 个 hunk）并在干净树上 `git apply --check` / `git apply`，
   全部通过，宏落在 `:837`。这说明上一轮的“无 context 导致宏被 relocate”缺陷已按
   预期修好，且修正补丁对代码是**纯空白变化**，不改变语义。
2. **模块 identity 与保留的 v3 归档一致。** 新评论的
   `module_srcversion=51DFC51C0A9DA4E791A58DB`、`output_ko_sha256=4c5cfc60…`、
   `module_ko_xz_sha256=adef000a…` 三项都已出现在 2026-12-03 归档的
   `build/m5ioe1-v3-w1-build.log` 中；因此“重建模块与旧模块一致”这一说法至少与保留
   证据不矛盾，provenance 叙事（`2c3e9b43` + `0003` = `c95cb713`）也自洽。
3. **新证据包不可达，是本轮唯一阻塞项。** `files/35829779/…zip` 在多次请求（含
   `?download=1`、`?raw=1`）下均返回 HTTP 404；同一时刻本 thread 里更早的三个附件
   仍返回 302 并可下载（v3 归档 78,386 字节、sha256 `3be06bd4…` 复算一致）。因此
   以下内容无法核验：
   - `patch_sha256=4b325417…` 及补丁头部的 `From:` 身份；
   - `0003-m5ioe1-pwm-hold-inactive-level.patch` 是否只改 PWM disable 行为；
   - `2c3e9b43… + 0003 = c95cb713…`（缺 `0003`，无法计算）；
   - 新归档自身 `sha256=ed366366…`、W=1 构建日志与“逐字节重建”；
   - 归档内 16 项 per-file hash、source states 与 lockdep/W=1 证据。
4. 上一轮遗留的两项说明本轮已由作者补上：3329 mV 明确写成由 scale 反推（而非独立
   启动行）；v3 lockdep 运行不再与 v2 的 OPS 直接比较。这两点无进一步问题。

## 证据等级

**code-level verification**：固定 commit `4f7aeee9` 的上游源码、保留的 v3 补丁、
`git apply` / GNU `patch` 的可执行复现，以及对作者评论和保留归档的逐项比对。

- `hardware validation`：`NOT RUN`（本机无 CardputerZero）；
- `virtual-device validation`：不适用（`cardputer-zero` 为独立 Linux 后端，
  `supported=false / creatable=false`；被测对象是 ARM64 IIO 内核模块）；
- 内核构建、`W=1`、lockdep：`NOT RUN`，本轮只审阅作者日志，未复跑。

## 关键证据

- `evidence/archive-access.txt`：四个附件 URL 的 HTTP 状态对比；新附件 404，旧附件
  302/200，排除“本机网络整体不可达”。
- `evidence/hash-repro.txt`：`3120508…` → `6c561f7a…` → `2c3e9b43…` 的复现，空白行
  差异 diff，以及 4 个 hunk 的 anchored 补丁在干净树上的 `git apply` 结果。
- `evidence/git-apply-defect.txt`：superseded 补丁经 `git apply` 仍把宏放到 `:1457`，
  产物 `5515fdc1…`，证明本轮修的是真实缺陷。
- `evidence/retained-v3-crosscheck.txt`：2026-12-03 构建日志中的
  `c95cb713…`、`4c5cfc60…`、`adef000a…`、`51DFC51C…` 与新评论的对应关系。
- `patches/0002-m5ioe1-iio-share-parent-state.patch`：保留的 v3 补丁原件
  （`7aa3c670…`），作为复现输入。
- `patches/0002-corrected-reconstructed.patch`：由 `2c3e9b43…` 状态重新生成的
  anchored 补丁（`fbf96e32…`），**不是**作者附件里的 `4b325417…`，仅用于证明该
  源码态可被 `git apply` 干净应用。
- `code/repro.sh`：一键复现上述三步。

## 未覆盖项

- 新证据包（`ed366366…`）未取得，无法校验其内部 per-file hash、补丁头身份、
  `0003` 内容、W=1 日志、重建产物与 lockdep 原始记录。
- `0003` 是否只改 PWM、是否顺带移动了 `m5ioe1.c` 中 ~10 行（使 `u32 arg` 告警从
  `:1077` 移到 `:1087`），无法从缺失的归档验证。
- 未复跑 ARM64 内核构建、`W=1`、lockdep 或实机首读；作者硬件结论仍为“审阅”而非
  “复现”。
- 未审计仓库外是否有用户态依赖 VREF 的 `scale` 属性（上一轮已确认仓库内无引用）。
- 未 push 上游、未关闭 issue、未改动他人仓库。

## 回滚

本记录只写工作日志仓库，无运行时代码或设备状态变更，无需回滚。
