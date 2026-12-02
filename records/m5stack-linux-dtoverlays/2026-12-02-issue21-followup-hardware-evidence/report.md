# M5IOE1 IIO 电压刻度问题：作者第三轮证据复核报告

## 1. 背景与现象

`m5stack/m5stack-linux-dtoverlays#21` 报告：M5IOE1 Linux IIO 驱动 probe 之后，第一次读
`in_voltage0_scale` 为 0，只有先读一次 VREF raw 才变成正确值。根因是
`m5ioe1_adc_setup()` 先用 `*priv = *m5ioe1` 把父对象整体复制进 IIO 私有区，之后才给父对象的
`vref_mv` 赋值，IIO 副本永远拿不到初值；读 VREF 时又把 mV 写回同一个副本，于是 scale 看似“自愈”。

我上一轮（[comment 7346283830](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7346283830)）
以宿主 harness 复现了该机制并确认作者的 wrapper 方案有效，同时提出两点：

1. 运行时 VREF 分支没有 0 值守卫，瞬态 0 读会把权威 `vref_mv` 打成 0，症状永久复发；
2. 整体复制 mutex 违反内核锁文档，且 lockdep 会把副本视作独立锁类。

作者本轮（[comment 7359914242](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7359914242)）
给出修订补丁，并补充了真实内核构建、实机首读与动态 lockdep 证据。

## 2. 本轮实际做了什么

| 项 | 方式 | 结果 |
| --- | --- | --- |
| 补丁哈希 | 下载线程附件与压缩包，对比包内补丁 sha256 | 包内副本 = 正文声明的 `1cc9c83c…`；线程内旧附件仍是上一版 `53476954…` |
| 可应用性 | 对当前 `main` 原始文件 `git apply --check` / `git apply` | 4 个 hunk 全部成功，偏移 ±1；无 fuzz、无 reject |
| 写入面审计 | 应用后 grep `vref_mv`、`iio_priv` | 仅剩探针一处写入 + 0→3300 兜底；读路径经 `iio->parent` |
| 行为回归 | 宿主 harness：原版 vs 修订补丁，含强制 0 值 VREF | 修订版首读 `0.827148438`，VREF 读前后不变，zero-VREF 后仍为 `0.827148438` |
| 作者证据核对 | 解包，逐项对照 README 哈希、identity、kernel.config、lockdep 统计、dmesg delta | 全部自洽；详见 `evidence/author-evidence-review.txt` |

## 3. 执行环境与命令

- 主机：macOS arm64，clang（Apple），`-Wno-incompatible-function-pointer-types` 以对齐桩头文件签名。
- 基线源码：`curl` 取 `raw.githubusercontent.com/.../main/modules/m5ioe1-1.0/m5ioe1.c`，
  sha256 `31205081…f9b3`、1452 行，与上一轮记录的固件哈希相同（`main` 未漂移）。
- 复现：`code/harness/run.sh` —— 从原始 `m5ioe1.c` 复制出构建树，`git apply` 本目录补丁，
  用桩化的 kernel/regmap/IIO 头编译 `m5ioe1_probe()` 与 `m5ioe1_iio_read_raw()` 两个版本并对照执行。
- 桩设置：`REV=0x5A`、`REF_VOLT=3388`、`ADC_D=2424`；零值场景把 `REF_VOLT_L/H` 置 0 后再读 VREF。

## 4. 关键观察

### 4.1 修订补丁确实改为“探针单一所有者”

应用后 `vref_mv` 的全部出现位置：

```text
165:    u16 vref_mv;                       /* 父对象字段 */
809:            *val = m5ioe1->vref_mv;   /* SCALE 读取，经 iio->parent */
879:    m5ioe1->vref_mv = vref_l | (vref_h << 8);   /* 探针唯一写入 */
880:    if (m5ioe1->vref_mv == 0)
881:        m5ioe1->vref_mv = 3300;        /* 原有兜底 */
```

`iio_priv()` 只剩 `:795`（读路径取包装）与 `:858`（setup 填 `parent`）两处。也就是说，
`m5ioe1_iio_read_raw()` 之后所有分支用的都是父对象的权威状态，IIO 私有区里只有一个指针。

### 4.2 我上一轮的两点都被闭环

```text
=== stock main ===
in_voltage0_scale (first)  = 0.000000000
in_voltage5_raw (VREF)     = 3388
in_voltage0_scale (after)  = 0.827148438
scale after zero-VREF raw  = 0.000000000     <- 瞬态 0 值把 scale 永久打回 0

=== revised author patch ===
in_voltage0_scale (first)  = 0.827148438
in_voltage5_raw (VREF)     = 3388
in_voltage0_scale (after)  = 0.827148438
scale after zero-VREF raw  = 0.827148438     <- 不再受影响
```

补丁并没有给运行时分支加 `if (!*val) return` 之类的守卫，而是直接删掉写回语句，让 VREF 读数
只作为该通道的 raw 返回。因此 0 值隐患是“按构造消失”，比我建议的补守卫更稳。

### 4.3 作者证据的内部一致性

- 包内 README 的 6 个 SHA-256 全部校验 OK（`shasum -c`）。
- lockdep run2 `identity.txt`：`kernel=6.18.39-v8`、`module_srcversion=4BCCF8809B146DE684F1905`、
  `m5ioe1.ko.xz` sha256 `8895156…`，与正文一致。
- `kernel.config`：`PROVE_LOCKING`/`DEBUG_LOCK_ALLOC`/`DEBUG_MUTEXES`/`DEBUG_LOCKDEP`/
  `DEBUG_ATOMIC_SLEEP`/`LOCK_STAT`/`IKCONFIG`/`IKCONFIG_PROC` 全 `=y`。
- `lockdep-stats-before/after`：`debug_locks: 1` → `1`；`locking-errors.txt` 与 `dmesg.delta.txt` 均 0 字节。
- `/proc/lockdep` 片段同时出现 `&m5ioe1->lock`（`OPS: 56016`）与
  `m5ioe1:276:(&m5ioe1_regmap_config)->lock`（`OPS: 168114`），并有
  `&m5ioe1->lock → m5ioe1 regmap lock` 的嵌套边，无环报告。
  56016/14000 = 4.0，正好对应每序列 4 次加锁，说明锁是真被并发路径取用的。

### 4.4 正文数字与附件日志不一致（需作者澄清，不影响机制结论）

| 来源 | raw | scale before | vref raw | 隐含锁存 vref |
| --- | --- | --- | --- | --- |
| 正文内联块 | 2442 | 0.814453125 | 3333 | 3336 |
| `m5ioe1-iio-fixed.txt`（`8A6F1769…`） | 2444 | 0.813720703 | 3336 | 3333 |
| `lockdep-run2/first-scale.txt`（`4BCCF880…`） | 2438 | 0.814453125 | 3336 | 3336 |

`scale = 锁存 vref / 4096`：`0.814453125×4096 = 3336`，`0.813720703×4096 = 3333`。
两份附件日志各自自洽，正文内联块把两次运行的数字混在一起，且未注明 `module_srcversion`。
这不影响“首读有效、VREF 读前后不变”的结论（两份日志都体现该不变式），但影响证据可追溯性。

## 5. 影响面、兼容性与风险

- 影响面：仅 `modules/m5ioe1-1.0/m5ioe1.c` 的 IIO 私有数据布局与两处函数体，GPIO/PWM/pinctrl
  路径未改；`m5ioe1_iio_priv` 仅在本文件内使用。
- 兼容性：sysfs 属性名不变；`in_voltage*_scale` 从“0 直到读 VREF”变为“首读即有效”，属修复方向。
  语义变化是 `vref_mv` 在模块生命周期内固定为探针锁存值（含 0→3300 兜底），不再随运行时 VREF 读刷新。
- 风险：`iio->parent` 依赖父子生命周期顺序。二者都由同一 `dev` 的 devm 分配，`indio_dev` 晚于父对象
  分配，devm 逆序释放时会先释放 `indio_dev`，指针不会悬空。该点在补丁中未加注释说明，建议提交信息里写明。

## 6. 未覆盖项

- 实机首读、`W=1` 内核构建、动态 lockdep 均为 `NOT RUN`：本机无 CardputerZero、无 6.18 内核头、
  容器运行时不可用；Device Service 的 `cardputer-zero` profile 不可创建（独立 Linux 后端），
  因此没有 virtual-device 通道。作者日志是**审阅**，不是复现。
- 3 mV 的“探针锁存 vs ADC 实测”差值本身合理（探针读 REF_VOLT 寄存器、ch5 是 ADC 实测），
  但未在真机独立复现。
- run1 的 `gpiochip_set → SPI → drm_mipi_dbi` 告警未复现；作者已用隔离复跑（告警计数 28→28）声明
  与本改动无关，我未独立验证该隔离手法。
- 未验证 `W=1` 是否真的作为参数传入（日志只有 `CC [M]`/`LD [M]`，无 make 命令行）。

## 7. 发布与回滚

- 对上游只做一条英文评论，不 push、不关闭 issue、不改他人仓库。
- 本记录可原样回滚：删除本目录即可，不影响其他记录与上游状态。
