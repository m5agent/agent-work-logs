# 报告：issue #21 v3-corrected 归档与补丁链复核

## 背景与目标

`m5stack/m5stack-linux-dtoverlays#21` 是 CardputerZero 上 M5IOE1 IIO `vref_mv`
被复制成陈旧副本、导致首次 `in_voltage0_scale` 读为 0 的修复讨论。上一轮
（2026-12-04，记录 `2026-12-04-issue21-v4-artifact-access`）确认修正补丁源码态可复现，
但作者新归档 `files/35829779/…zip` 返回 404，因此请作者重传并说明 `0003` 仅限 PWM。

作者随后连发三条仅含附件、无正文的评论：
`2026-12-04` 的归档、`0002`、`0003`。本轮目标：核验重传件是否闭合上一轮的两个请求，
以及 `0003` 的 scope、构建日志与模块产物是否自洽。

## 方法与证据

1. 匿名 `curl` 拉取三个附件，记录 HTTP 状态、字节数与 SHA-256；以仍 404 的旧 URL 作对照。
2. 解包 `m5ioe1-issue21-v3-corrected-20261203.zip`（条目使用反斜杠路径，需按 `\` 归一化），
   对 README 清单逐条复算 SHA-256。
3. 以归档内 `source/m5ioe1-upstream.c` 建立临时 git 仓库，`git apply` `0002` 后比对
   补丁 `index` 行的 blob 哈希与实际 `git hash-object`，再应用 `0003`，比对最终源码哈希。
4. 读构建日志：编码、`make` 命令行、pinned commit、三份源码哈希、产物哈希、srcversion/vermagic；
   把两条告警的行号与归档源码对应行对齐。
5. 用 LLVM `objdump --triple=aarch64` 反汇编归档内 `.ko` 的 `m5ioe1_pwm_apply`，确认
   disabled 分支是两次 `regmap_write` 且函数内无 `regmap_update_bits`，并读取 `srcversion`/`vermagic`。
6. 在打完两个补丁的源码里检索 `m5ioe1_pwm_disable_all()` 的定义与调用点，确认 `0003`
   未覆盖的路径；检查两个补丁的邮件头身份字段。

## 结果

- 归档与两个补丁均可下载，哈希与作者声明一致；归档清单 19/19 通过。
- `0002`：`c2fd957… → 8f94b34…`（与 `index` 行完全一致）→ `2c3e9b43…`，宏在 `:837`。
  blob 哈希相等说明补丁 context 与 pinned 源码逐字节匹配，不存在 fuzz/offset。
- `0003`：单 hunk，仅 `m5ioe1_pwm_apply()`；`2c3e9b43… + 0003 = c95cb713…`，与归档
  `source/m5ioe1-compiled-after-0002-0003.c` 及构建日志的编译源码哈希一致。
- 构建日志为 UTF-8，含完整 `make` 行、pinned commit、三份源码哈希、`output_ko_sha256`、
  `module_srcversion`、`module_vermagic`；`u32 arg` 在 after-0002 源码 `:1077`、在编译源码
  `:1087`，差值 10 行正是 `0003` 的净增行；`m5ioe1_gpio_set_void` 在 `:411`。
- `.ko` 反汇编：disabled 分支 `regmap_write(regmap, PWM_L, 0)` 后
  `regmap_write(regmap, PWM_H, 0x80 | (POL ? 0x40 : 0))`，函数内 6 个调用点全为
  `regmap_write`，无 `regmap_update_bits` —— `0003` 确实编入该模块。
- 遗留：`m5ioe1_pwm_disable_all()` 仍清 `PWM_EN`，被 probe（`:646`）与 shutdown（`:1416`）
  调用，`0003` 要修的 latch 点亮在关机/热重启路径仍可发生；`0003` 邮件头缺邮箱与 `Date:`。

## 影响面与风险

- 本轮只做只读复核：未改上游仓库、未关闭 issue、未 push 作者分支。
- 结论为 code-level verification：补丁应用、源码/产物哈希、反汇编均可复现；内核构建、
  `W=1`、lockdep 与实机行为未复现，作者硬件结论按审阅对待。
- 建议作者统一 `m5ioe1_pwm_disable_all()` 的 disable 语义（或注明关机清 EN 是有意为之），
  并在提交 series 前补齐 `0003` 的作者身份。

## 未覆盖

- 未在实机观察关机/热重启时 IO10 背光行为；第 6 点为源码级推断。
- 未重建模块（无 Linux 6.18 ARM64 工具链），未重跑 lockdep。
- 未验证 `adef000a…`（`.ko.xz`）与 `4c5cfc60…` 的字节关系；xz 输出随工具链变化。
