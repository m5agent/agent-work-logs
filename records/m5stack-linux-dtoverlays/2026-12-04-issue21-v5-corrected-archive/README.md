# m5stack/m5stack-linux-dtoverlays #21 后续：v3-corrected 归档重传与补丁链复核

- 日期：`2026-12-04`
- 结果：`PASS`（归档可取、19/19 清单哈希一致、补丁链精确复现 `2c3e9b43…` → `c95cb713…`、构建日志与模块产物自洽；内核构建/实机仍为审阅而非复现）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21 ，作者 OyczE 在 2026-12-04 连发三条仅含附件的评论：[7403986305](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7403986305)（归档）、[7403995996](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7403995996)（0002）、[7403997854](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7403997854)（0003）
- 源码版本：`m5stack/m5stack-linux-dtoverlays` @ `4f7aeee9fc103ebb03d22cac476bb191ecfb321e`；`modules/m5ioe1-1.0/m5ioe1.c` sha256 `31205081717c4051808458a37149ec26f99a1f12bb3cb187cef6dc178977f9b3`
- 环境：macOS arm64；无 CardputerZero 实机；Device Service `cardputer-zero` 为 `supported=false / creatable=false / backend_ready=false`（独立 Linux 后端），无虚拟设备通道；无 Linux 6.18 内核头，未做内核构建

## 结论

1. 上一轮的两个请求都已满足：归档 `files/35853535/…zip` 现可下载（`200`，103,706 bytes，
   sha256 `ed366366…cbdd`），`0002`（`4b325417…`）与 `0003`（`bb731429…`）也已单独挂出。
2. 归档 README 的 19 条 per-file SHA-256 全部复算一致，含构建日志、`.ko`、实机首读、
   lockdep 原始文件与三份源码状态。
3. 补丁链精确可复现：在 pinned 源码上 `git apply` `0002`，补丁 `index` 行的
   `c2fd957… → 8f94b34…` 与实际 git blob 哈希逐字节相符（说明 context 无 fuzz、无 offset），
   结果 `2c3e9b43…`，VREF 宏落在 `:837`；再应用单 hunk 的 `0003` 得 `c95cb713…`，
   与归档中的“实际编译源码”一致。上一轮“`c95cb713` 只能推断”的限制解除。
4. `0003` 只有 1 个 hunk，全部位于 `m5ioe1_pwm_apply()`，确实不触碰 IIO parent-state/VREF
   代码；其净 +10 行正好解释 `u32 arg` 告警从 `:1077` 移到 `:1087`，且两条告警在归档源码中
   精确落在 `u32 arg` 与 `m5ioe1_gpio_set_void` 上。上一轮 W=1 日志“无命令、无产物哈希、
   行号漂移”的三点疑问全部消除。
5. 不止比对源码：附带 `.ko` 为未 strip 的 aarch64 relocatable，`srcversion=51DFC51C0A9DA4E791A58DB`、
   vermagic 与实机记录一致；反汇编 `m5ioe1_pwm_apply` 的 disabled 分支确有两次
   `regmap_write`（先 `PWM_L=0`，再 `PWM_H=EN|POL`），且该函数内无 `regmap_update_bits`
   —— 即 `0003` 已编入实机记录所指的同一模块，而非仅存在于源码层。
6. 仍有一处语义未统一：`m5ioe1_pwm_disable_all()`（`:587`）仍写 `H=0` 清 `PWM_EN`，
   并被 `m5ioe1_pwm_setup()`（`:646`，probe）与 `m5ioe1_shutdown()`（`:1416`）调用；
   `0003` 修好的 latch 点亮路径在关机/热重启与首次 `apply` 之前仍可达。
7. 次要：`0003` 的邮件头只有 `From: OycZERO maintainers`，无邮箱、无 `Date:`（`0002` 两者都有）；
   若按 series 提交需补有效身份。

## 关键证据

- `evidence/archive-access.txt`：三个新附件 `200` 与哈希；旧 404 URL 仍 `404`（对照）
- `evidence/manifest.txt`：归档 README 清单 19/19 复算一致
- `evidence/patch-chain.txt`：blob `c2fd957…`/`8f94b34…`、`2c3e9b43…`、宏 `:837`、`c95cb713…`、单 hunk
- `evidence/build-and-module.txt`：UTF-8 日志、命令/产物哈希、告警行号落点、`.ko` 身份与反汇编
- `evidence/pwm-scope.txt`：`0003` 头部与唯一 hunk、`disable_all` 三处调用点、`From:` 对比
- `patches/`：作者本轮挂出的 `0002`、`0003` 原件
- `code/repro.sh`：一键复现

## 未覆盖项

- 内核构建、`W=1`、lockdep、实机首读均为 `NOT RUN`；作者硬件结果仍为审阅而非复现。
- 未尝试把 `4c5cfc60…` 重新压成 `adef000a…`（xz 输出依赖工具链版本），实机模块与重建
  模块的绑定依赖 `srcversion` + 作者日志，不是字节级证明。
- `0003` 上电/关机时的实际背光行为未在实机观察；第 6 点属源码级观察。
- 未 push 上游、未关闭 issue、未改动他人仓库。

## 回复

- 发布唯一英文评论：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7404063527
  （结论：归档与补丁链全部闭合；一处 `m5ioe1_pwm_disable_all()` 仍清 `PWM_EN`；`0003` 缺作者身份）
- issue 保持 `OPEN`；未关闭、未 push 上游、未改动他人仓库。
