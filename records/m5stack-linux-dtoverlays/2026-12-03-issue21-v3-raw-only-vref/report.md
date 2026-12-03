# M5IOE1 IIO VREF 单所有者修复：v3（raw-only VREF）复核报告

## 1. 背景

`m5stack/m5stack-linux-dtoverlays#21` 的现象：M5IOE1 Linux IIO 驱动 probe 后第一次读
`in_voltage0_scale` 返回 0，只有先读一次 VREF raw 才“自愈”。根因是
`m5ioe1_adc_setup()` 在父对象 `vref_mv` 初始化之前把整个 `m5ioe1_priv` 复制进 IIO 私有区，
读 VREF 时又把 mV 写回同一份副本。

上一轮（comment 7360014359）我确认了作者的 wrapper 方案和“probe 单写者”修订，并提出两点
待办：评论内联 A/B 数字混用了两次构建；VREF 通道仍按 `vref/4096` 暴露 SCALE，而 raw 本身
已是 mV（`in_voltage5_scale` 不可用）。

作者本轮（comment 7373871872）给出 v3：VREF 改为独立 raw-only 通道定义、更正 v2 数字，
并补充 v3 的 W=1 构建、冷启动首读、14,000 序列 lockdep 与可复现构建回放。

## 2. 本轮实际做了什么

| 项 | 方式 | 结果 |
| --- | --- | --- |
| 归档哈希 | ZIP / 补丁 / README 表内 16 个 payload | 全部与声明一致 |
| 可应用性 | 对 `main` `a3fd3e8` 分别用 GNU patch、`git apply`、`git am` | GNU patch 正确；git 系把 hunk 4 追加到文件尾，编译失败 |
| 写入面 | 应用后 grep `vref_mv` / `iio_priv` | 仅 probe 一处写入 + 0→3300 兜底，读路径经 `iio->parent` |
| 行为回归 | 宿主 harness：stock vs v3，首读、VREF 前后、强制零 VREF、通道 mask | v3 首读 `0.827148438`、VREF 前后不变、零 VREF 后不变；mask `0x1` |
| 数字核对 | v2/v3 正文数字与归档日志、scale 反推 | v2 已更正；v3 `0.812744140` = 3329/4096，比 3333 低 4 mV，符合单写者语义 |
| lockdep | identity、8 个 CONFIG、stats、并发文件、OPS 计数 | 自洽；v3 OPS 为 28010，只有上轮 56016 的一半负载 |
| 构建 provenance | 日志 patched source hash / 告警行号 vs 本地复算 | 不一致：`c95cb713…` vs `6c561f7a…`，`arg` 告警 1087 vs 1077 |

## 3. 环境与命令

- 环境：macOS arm64，clang，git 2.55.0，GNU patch；无 CardputerZero，无 6.18 内核头，容器不可用。
- Device Service：`GET http://127.0.0.1:8787/api/v1/devices` 中 `cardputer-zero` 仍为
  `supported=false / creatable=false / backend_ready=false`，`missing_runtime_files` 含
  `__missing_qemu__`、`__missing_rom__`，`warnings` 为 `not an ESP32 firmware target`。
  该目标是 ARM64 Linux 内核模块，虚拟设备通道不适用，降级为宿主 harness。
- 复现：`code/harness/run.sh`（从 `m5ioe1.c` + `patches/0002-…patch` 重建；GNU patch 变体
  与 git apply 变体各一份）。

## 4. 复核结果

### 4.1 补丁逻辑

v3 与 v2 的差异只有两处：删除 VREF 读路径中的 `m5ioe1->vref_mv = *val`，以及新增
`M5IOE1_VREF_CHANNEL`（只含 RAW）。应用后：

- `vref_mv` 写入点：`m5ioe1.c:887`（probe）与 `:888-889`（0→3300 兜底），无其他写者；
- `iio_priv()` 只在 `:795`（read_raw）与 `:866`（setup）出现；
- 通道 5 mask 为 `BIT(IIO_CHAN_INFO_RAW)`，通道 0-4 仍为 `RAW|SCALE`；
- 通道 5 raw 仍是 `REF_VOLT` 寄存器原值（mV），语义未变。

### 4.2 宿主 harness A/B

```
stock : parent->vref_mv=3388 iio_copy->vref_mv=0
        first scale 0.000000000 -> VREF raw 3388 -> 0.827148438
        zero-VREF raw 后 0.000000000；vref mask 0x3
v3    : first scale 0.827148438 -> VREF raw 3388 -> 0.827148438
        zero-VREF raw 后 0.827148438；vref mask 0x1，normal mask 0x3
```

即上轮指出的“瞬态 0 值把 scale 永久打回 0”的残留隐患在 v3 中仍然不存在。

### 4.3 数字自洽性

`0.812744140 × 4096 = 3329.0`（IIO 把 3329/4096 = 0.812744140625 截断到 9 位）。
probe 锁存 3329 mV、运行时 VREF 读到 3333 mV，差 4 mV，正好体现“读 VREF 不再改写锁存值”。
v2 更正块（`2444 / 0.813720703 / 3336 / 8A6F1769…`）与 2026-12-02 归档
`evidence/m5ioe1-iio-fixed.txt` 完全一致。

### 4.4 lockdep

8 个 CONFIG 全 `=y`；`debug_locks` 前后均 1；`locking-errors.txt`、`dmesg.delta.txt` 0 字节；
三档并发 2000/4000/8000 全 PASS。`&m5ioe1->lock` OPS 28010（=2×14000+10），regmap 锁
84092（=6×14000+92），与 14,000 序列自洽。但上轮同一 14,000 序列的对应值是 56016
（4/序列），说明本轮每序列实际锁操作数减半，两轮不是同一负载，不能直接横向比较。

### 4.5 补丁应用缺陷（需修）

hunk 4 的头部是 `@@ -832,0 +837,8 @@`，零 context。GNU patch 用行号把它插到 `:836`
（通道数组之前），正确；`git apply` 2.55.0 报 “succeeded at 1457 (offset 620 lines)”，
把宏放到 `MODULE_LICENSE` 之后，`git am` 同样。该产物编译失败：

```
error: call to undeclared function 'M5IOE1_VREF_CHANNEL'
error: initializer element is not a compile-time constant
```

建议用 `git diff -U3` 重新生成，或把 `#define M5IOE1_VREF_CHANNEL` 紧挨
`M5IOE1_ADC_CHANNEL` 定义，使 hunk 有可锚定的上下文。

### 4.6 构建 provenance 不一致（非阻塞）

构建日志记录 `patched_build_source_sha256=c95cb713…`；本地对 pin 提交 `4f7aeee9`（其
`m5ioe1.c` 哈希与 `main` 相同）应用 v3 得到 `6c561f7a…`。日志中 `u32 arg` 告警在
`:1087`，补丁后应为 `:1077`；`m5ioe1_gpio_set_void` 在 `:411`，与补丁后一致。说明构建树在
VREF 宏之后、`m5ioe1_pinconf_set()` 之前还有约 10 行补丁未包含的本地改动。该模块因此
不能由“pin 提交 + v3 补丁”精确重建；需作者说明或附构建源。

## 5. 兼容性与影响面

- 删除 `in_voltage5_scale` 是用户态可见 ABI 变化；补丁提交信息已说明。仓库内文档/工具没有
  引用该属性（只有 CoreMP135 的通用 IIO 文档），仓库外消费者未审计。
- 正常电压通道属性不变；温度通道不变。
- 回滚：直接 revert 该补丁即可，无持久化状态或数据迁移。

## 6. 未覆盖项

- 实机 / 内核构建 / lockdep 均为 `NOT RUN`，只审阅作者证据。
- 4 mV 探针-运行时差值未独立复现；归档未含探针启动行，3329 由 scale 反推。
- `signed_update_sha256` 无法复核（更新包被排除在归档外）。
- 仓库外 `in_voltage5_scale` 消费者未审计。
