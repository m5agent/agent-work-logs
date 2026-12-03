# m5stack/m5stack-linux-dtoverlays #21 后续：v3 原始值-only VREF 修订复核

- 日期：`2026-12-03`
- 结果：`PARTIAL`（本机代码层复核通过；作者的实机、内核构建与 lockdep 证据只做审阅，未复跑；补丁本身有一个 git 应用缺陷和一处构建 provenance 不一致）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21 ，作者 OyczE 的第四轮评论 [7373871872](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7373871872)（2026-12-03T09:34:13Z）
- 源码版本：`m5stack/m5stack-linux-dtoverlays` @ `a3fd3e83c0247e16e194e7e40f7fc1f5be933dd4`（`main`）；驱动 `modules/m5ioe1-1.0/m5ioe1.c` 1452 行，sha256 `31205081717c4051808458a37149ec26f99a1f12bb3cb187cef6dc178977f9b3`（与上一轮同一份源码；作者 pin 的 `4f7aeee9` 中该文件哈希相同，未漂移）
- 环境：macOS arm64；无 CardputerZero 实机；Device Service `cardputer-zero` 仍为 `supported=false / creatable=false / backend_ready=false`，缺 `__missing_qemu__`、`__missing_rom__`，无虚拟设备通道；无 Linux 6.18 内核头文件；容器运行时不可用

## 结论

1. 上一轮我提的两点都已闭环：评论正文的 v2 A/B 块现在与归档 `m5ioe1-iio-fixed.txt` 逐行一致
   （`8A6F1769…`，`2444 / 0.813720703 / 3336`），provenance 混用已更正；VREF 通道改为
   raw-only（`info_mask_separate = BIT(IIO_CHAN_INFO_RAW)`），`in_voltage5_scale` 不再生成，
   我上轮指出的 `vref/4096` ABI 瑕疵随之消失。
2. 单所有者成立：应用 v3 后 `vref_mv` 只有 probe 一处写入（`:887`）和 `0 → 3300` 兜底
   （`:888-889`）；读路径经 `iio->parent`（`:795`），运行时 VREF 读不再回写。
3. 宿主 harness 复跑（真实驱动源码 + stub 内核/IIO 头）：首读 `in_voltage0_scale` 即
   `0.827148438`（stock `0.000000000`），读 VREF 后不变，强制零 VREF 后仍为 `0.827148438`
   （stock 掉回 0）；通道 5 mask 为 `0x1`，通道 0-4 保持 `RAW|SCALE`。
4. 作者 v3 数字自洽：`0.812744140 × 4096 = 3329`，即 probe 锁存的 3329 mV（IIO 9 位截断），
   比运行时读到的 3333 mV 低 4 mV，正是“probe 单写者、运行时读不改 scale”的预期结果。
5. **补丁 hunk 4 无 context**：`git apply` / `git am` 会把新增的 `M5IOE1_VREF_CHANNEL` 宏
   追加到文件末尾（`MODULE_LICENSE` 之后，`:1457`），产物编译失败（`call to undeclared
   function 'M5IOE1_VREF_CHANNEL'`）；GNU `patch` 按行号插到 `:836` 才正确。需用
   `git diff -U3` 重新生成或把 `#define` 挪到 `M5IOE1_ADC_CHANNEL` 旁边。
6. 构建 provenance 仍有一处对不上（非阻塞）：构建日志的 `patched_build_source_sha256`
   为 `c95cb713…`，而 pin 提交 + v3 补丁得到 `6c561f7a…`；日志里 `u32 arg` 告警在 `1087`，
   补丁后应为 `1077`，即构建树在补丁之外还有约 10 行本地改动。需说明或附上构建源。
7. 评论正文的 `[…zip](ARCHIVE_URL_PLACEHOLDER)` 是字面占位符，真实附件在评论末尾
   （`files/35795986/...`）。

## 关键证据

- `evidence/hash-check.txt`：ZIP `3be06bd4…`、补丁 `7aa3c670…` 与正文一致；归档 README 的 16 个 payload 哈希全部 OK
- `evidence/patch-apply.txt`：对 `main` 的 `git apply --check`（hunk 4 offset 620、落在文件尾）、`git apply`/`git am` 与 GNU `patch` 的落点对照、产物哈希与告警行号
- `evidence/harness-v3.txt`：stock 与 v3 的 A/B（首读、VREF 前后、零 VREF、通道 mask），以及 git 应用变体的编译失败
- `evidence/author-evidence-review.txt`：哈希链、v2/v3 identity、首读算术、lockdep 配置/统计/并发、构建 provenance 差异、ABI 与评论占位符
- `patches/0002-m5ioe1-iio-share-parent-state.patch`：v3 补丁原件（sha256 `7aa3c670…`）
- `code/harness/run.sh`：从原始 `m5ioe1.c` + 本目录补丁重建 harness，分别用 GNU patch / git apply 应用并跑 A/B

## 未覆盖项

- 实机、内核构建、lockdep 均为 `NOT RUN`：无 CardputerZero、无 6.18 内核头、容器不可用；作者日志为审阅而非复现。
- 未独立复现 4 mV 探针-运行时差值；归档未包含 `Reference voltage: 3329 mV` 的启动行，3329 由 scale 反推。
- v3 的 lockdep 运行在同一 14,000 序列下 `&m5ioe1->lock` OPS 为 28010，只有上轮 56016 的一半，说明每序列实际锁操作数不同；该轮 PASS 本身成立，但两轮不能当作同一负载直接比较。
- 未审计仓库外是否有用户态依赖 `in_voltage5_scale`（仓库内文档/工具未引用）；ABI 删除已在补丁提交信息中说明。
- 未做任何持久化副作用操作：未 push 上游、未关闭 issue、未改动他人仓库。

## 发布

- 唯一英文评论：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7374056611
- issue 保持 `OPEN`；未 push 上游仓库、未关闭 issue、未改动他人仓库。
- 评论引用的是公开仓库快照 `c1894008`（发评时版本）；本文件在该快照之后补记评论链接。
