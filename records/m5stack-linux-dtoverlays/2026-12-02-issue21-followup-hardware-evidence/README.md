# m5stack/m5stack-linux-dtoverlays #21 后续：作者补齐 W=1 构建、实机首读与动态 lockdep 证据

- 日期：`2026-12-02`
- 结果：`PARTIAL`（本机代码层复核通过；作者的实机、内核构建与 lockdep 证据只做审阅，未复跑）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21 ，作者 OyczE 的第三轮评论 [7359914242](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7359914242)（2026-12-02T21:52:51Z）
- 源码版本：`m5stack/m5stack-linux-dtoverlays` @ `a3fd3e83c0247e16e194e7e40f7fc1f5be933dd4`（`main`）；驱动 `modules/m5ioe1-1.0/m5ioe1.c` 1452 行，sha256 `31205081717c4051808458a37149ec26f99a1f12bb3cb187cef6dc178977f9b3`（与上一轮记录同一份源码，未漂移）
- 环境：macOS arm64；无 CardputerZero 实机；本机 Device Service `cardputer-zero` 为 `supported=false / creatable=false / backend_ready=false`（reason「CardputerZero uses a separate Linux backend」），无虚拟设备通道；无 Linux 6.18 内核头文件；容器运行时不可用

## 结论

上一轮我提的两处缺口，本轮都已闭环，且第二处是按构造消除而非补兜底：

1. 运行时 VREF 写回已从补丁中删除。补丁应用到当前 `main` 后，`vref_mv` 只剩探针一处写入
   （`m5ioe1.c:879`）与 `0 → 3300` 兜底（`:880-881`）；`iio_priv()` 只出现在
   `:795`/`:858` 两处预期位置，读路径经 `iio->parent` 回到父对象。
2. 用真实驱动源码打的宿主 harness 复跑修订版补丁：首次 `in_voltage0_scale` 即
   `0.827148438`（原版 `0.000000000`），读 VREF 后不变；**强制 VREF 读到 0 之后 scale 仍是
   `0.827148438`**（原版会掉回 `0.000000000`）。即“瞬态 0 值把 scale 永久打回 0”的残留隐患
   已随该 hunk 消失。
3. 哈希与可应用性可独立核对：补丁 `1cc9c83c2d624f26ba36246798e7af658b4de53335ad24dfc87ea250fe5d88c8`
   与附件压缩包内的副本逐字节一致；对当前 `main` 四个 hunk 全部干净应用（偏移 ±1），补丁自身不引入新告警。

作者证据的内部一致性也逐项核对通过：包内 README 列出的 6 个 SHA-256 全部 OK；lockdep run2 的
`identity.txt`（srcversion `4BCCF880…`、`m5ioe1.ko.xz` sha256 `8895156…`）与其正文一致；
`kernel.config` 八个 `CONFIG_*` 全为 `=y`；`debug_locks` 前后均为 `1`；`locking-errors.txt`、
`dmesg.delta.txt` 均为 0 字节；`/proc/lockdep` 中 `&m5ioe1->lock` 的 `OPS: 56016`
（= 14000 序列 × 4 次加锁）说明该互斥量是真被并发取用的，不只是被登记。

## 关键证据

- `evidence/patch-hash-check.txt`：三个 sha256（线程内旧附件、压缩包、包内修订版补丁）与包内 README 的 6 项校验
- `evidence/patch-apply-check.txt`：对 `main` 的 `git apply --check`（4 hunk，偏移 ±1）、应用后的 `vref_mv`/`iio_priv` 全量 grep、产物 sha256
- `evidence/harness-followup.txt`：原版 vs 修订补丁的 harness 输出（含 zero-VREF 回归项）
- `evidence/author-evidence-review.txt`：作者三份日志的逐项核对，以及正文数字与附件日志不一致的三点
- `evidence/lockdep-run2/`：从作者包内提取的 run2 关键文件（identity / result / first-scale / lockdep 相关与统计 / 三档并发）
- `patches/0002-m5ioe1-iio-share-parent-state.patch`：修订版补丁（sha256 `1cc9c83c…`）
- `code/harness/run.sh`：从原始 `m5ioe1.c` + 本目录补丁重建 harness 并跑两组对照

## 需要作者补充的三点（不阻塞合并）

1. 正文内联的 A/B 数字（`2442 / 0.814453125 / 3333`）与两份附件日志都不一致，且混用了两个
   `module_srcversion`（`8A6F1769…` 与 `4BCCF880…`）。附件 `m5ioe1-iio-fixed.txt`
   （`2444 / 0.813720703 / 3336`）自洽：scale 对应探针锁存的 3333 mV，ch5 的 ADC 实测为 3336 mV。
2. `in_voltage5_scale` 仍按 `vref/4096` 暴露，而 ch5 raw 本身已是 mV：按附件数字
   `3336 × 0.813720703 = 2714.6 mV`（原版 `3388 × 0.827148438 = 2802.4 mV`），用户态拿 scale
   换算反而得不到 3336/3388。建议本补丁内直接去掉 VREF 通道的 `IIO_CHAN_INFO_SCALE`。
3. `W=1` 日志是 UTF-16LE 的 PowerShell 转录，编译 stderr 被包成 `NativeCommandError`；日志里
   有 `CC [M]`/`LD [M]` 但没有 make 命令行与产物哈希，且告警行号（411/1077）与当前 `main`
   （407/1065）差 8–12 行，构建快照的 commit 未注明。

## 未覆盖项

- 实机、内核构建、lockdep 三项均为 `NOT RUN`：无 CardputerZero、无 6.18 内核头、容器不可用；
  作者日志为审阅而非复现。
- 3 mV 探针-ADC 差值、以及 run1 中 `gpiochip_set → SPI → drm_mipi_dbi` 的显示告警未独立复现，
  后者作者已声明与本改动无关。
- 未做任何持久化副作用操作：未 push 上游、未关闭 issue、未改动他人仓库。
