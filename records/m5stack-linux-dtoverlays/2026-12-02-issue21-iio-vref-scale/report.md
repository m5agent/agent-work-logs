# M5IOE1 IIO voltage scale 首次读取为 0 —— 复核报告

## 1. 问题来源

issue #21（作者 OyczE，2026-12-02）报告：M5Stack CardputerZero 上 `m5ioe1` 驱动 probe 之后
第一次读 `in_voltage0_scale` 得到 `0.000000000`，先读一次 VREF 通道（`in_voltage5_raw`）后
scale 变成 `0.827148437`。作者同时给出了根因（整体结构体复制早于 `vref_mv` 初始化）与
修复方案（IIO 私有区只放父指针），并附了实机 PASS 日志。

本轮任务：只读复核该报告，判断结论是否成立、方案是否够用，发一条英文回复。

## 2. 复核结论

报告成立，三个论点逐条对上：

### 2.1 复制发生在初始化之前

`m5ioe1_adc_setup()`（`m5ioe1.c:842-891`）：

```c
850:    indio_dev = devm_iio_device_alloc(dev, sizeof(*priv));
854:    priv = iio_priv(indio_dev);
855:    *priv = *m5ioe1;              /* 复制：此时 parent->vref_mv == 0 */
...
863:    ret = regmap_read(m5ioe1->regmap, M5IOE1_REF_VOLT_L, &vref_l);
869:    ret = regmap_read(m5ioe1->regmap, M5IOE1_REF_VOLT_H, &vref_h);
875:    m5ioe1->vref_mv = vref_l | (vref_h << 8);   /* 只写父对象 */
876:    if (m5ioe1->vref_mv == 0)
877:        m5ioe1->vref_mv = 3300;
879:    dev_info(dev, "Reference voltage: %u mV\n", m5ioe1->vref_mv);
881:    ret = devm_iio_device_register(dev, indio_dev);
```

父对象由 `devm_kzalloc` 分配，复制时 `vref_mv` 为 0，`sizeof(*priv)` 取的是指针所指类型
的大小（结构体本身），所以分配大小没问题，问题纯粹是**值复制先于赋值**。
启动日志 `Reference voltage: 3388 mV` 打印的是父对象的值，与 IIO 实际使用的副本无关——
这也是日志看起来“已经对了”却仍然读到 0 的原因。

### 2.2 scale 读的是副本

`m5ioe1_iio_read_raw()`（`m5ioe1.c:788-818`）第一行 `m5ioe1 = iio_priv(indio_dev)`，
拿到的是副本；`IIO_CHAN_INFO_SCALE` 分支 `m5ioe1.c:805-807` 用副本的 `vref_mv`：

```c
804:        if (chan->type == IIO_VOLTAGE) {
805:            *val = m5ioe1->vref_mv;
806:            *val2 = M5IOE1_ADC_RESOLUTION;      /* 12 */
807:            return IIO_VAL_FRACTIONAL_LOG2;     /* scale = val / 2^12 */
```

副本 `vref_mv=0` → `0/4096` → `0.000000000`。

### 2.3 VREF 读取“修好”scale 是写到了副本上

`m5ioe1.c:721-722`：

```c
721:        *val = val_l | (val_h << 8);
722:        m5ioe1->vref_mv = *val;      /* m5ioe1 是副本 */
```

一次 VREF 读把副本刷成 3388，之后 scale = `3388/4096 = 0.8271484375`。这正是报告中
“读 VREF 是个副作用”的机制，也解释了为什么重启后又会回到 0（副本重新分配）。

## 3. 本机验证方式

无 Cardputer Zero 实机、无内核头文件、docker daemon 不可用（containerd 元数据目录只读），
因此没有走 hardware/virtual-device 路径。采用**宿主 harness 编译真实驱动源码**：
`code/harness.c` 定义 `-DDRV='"m5ioe1.c"'` 把驱动 `.c` 直接 include 进来，并提供
`stub/linux/*` 打桩（i2c_client、regmap 256 字节寄存器文件、gpio_chip、pwm_chip、
pinctrl、iio_dev/iio_priv、proc_fs、mutex 空实现、dev_* 日志）。
`m5ioe1_probe()` 真实执行，寄存器文件按报告预置：

- `0x02 M5IOE1_REV = 0x5A`
- `0x27/0x28 REF_VOLT = 3388`（`0x27=0x3C`、`0x28=0x0D`）
- `0xB8 HW_VERSION = 0x06`
- `0x16/0x17 ADC_D = 2424`（`0x16=0x78`、`0x17=0x09`）
- ADC_CTRL/TEMP_CTRL 返回 0 → busy 位不置位，轮询立即结束

然后直接调用驱动的 `m5ioe1_iio_read_raw()` 读 scale/raw，与 issue 的命令序列一一对应。

## 4. 执行结果

原样（`a3fd3e8`，`evidence/host-harness-stock.txt`）：

```
PROBE_STATE parent->vref_mv=3388 iio_copy->vref_mv=0
in_voltage0_raw            = 2424
in_voltage0_scale (first)  = 0.000000000
in_voltage5_raw (VREF)     = 3388
in_voltage0_scale (after)  = 0.827148438
POST_VREF parent->vref_mv=3388 iio_copy->vref_mv=3388 same_object=0
```

`parent->vref_mv=3388` 与 `iio_copy->vref_mv=0`、`same_object=0` 同屏出现，直接坐实
“IIO 用的是副本且副本没拿到 probe 期间算出的基准电压”。

应用报告方案（`patches/0001-iio-hold-parent-pointer.patch`，
`evidence/host-harness-proposed-fix.txt`）：

```
in_voltage0_raw            = 2424
in_voltage0_scale (first)  = 0.827148438
in_voltage5_raw (VREF)     = 3388
in_voltage0_scale (after)  = 0.827148438
```

首次读即有效，且读 VREF 后不再变化，与作者实机 `PASS` 一致。

### 4.1 与作者 patch 的对应关系

作者在 issue 下补了 `0002-m5ioe1-iio-share-parent-state.patch`（2026-12-02T12:59:56Z，
`https://github.com/user-attachments/files/35743967/0002-m5ioe1-iio-share-parent-state.patch`，
sha256 `53476954…7b3d`）。在 `a3fd3e8` 上 `git apply --check` 通过；应用后得到的 `m5ioe1.c`
与本轮 harness 使用的 `m5ioe1_patched.c` 逐字节相同（sha256 `7640c422…c6f4`）。
因此第 4 节的 `PASS` 结果可以直接读作对作者该 patch 的验证，而不只是对“同类改写”的验证。

## 5. 报告之外的发现

### 5.1 运行时 VREF 分支缺 0 值守卫（建议一并修）

setup 里有 `m5ioe1.c:876-877` 的 `if (vref_mv == 0) vref_mv = 3300;`，但运行时读 VREF 的
`m5ioe1.c:721-722` 没有同样的兜底。套用报告方案后，一次瞬时读到 0（总线抖动、芯片未就绪）
会把 `parent->vref_mv` 永久写成 0，scale 回到 0 —— 症状以另一条路径复发。
harness 已复现：`scale after zero-VREF raw = 0.000000000`（两个版本都一样）。
建议在 `m5ioe1_adc_read_raw()` 的 VREF 分支同样判断 0 并回退到 3300，或干脆不在这里写
`vref_mv`（probe 已经读过权威值）。

### 5.2 复制互斥锁的实际影响比“复制了内核对象”更窄

`struct m5ioe1_priv`（`m5ioe1.c:156-172`）里有 `struct mutex lock`。整个文件只有
`m5ioe1_adc_read_raw()` 加锁（`m5ioe1.c:660/784`），GPIO/PWM/pinctrl 路径都不加锁
（`regmap_update_bits` 自身有内部锁）。所以在当前代码里，副本的那把锁**只有 IIO 自己在用**，
probe 时也没人持有原锁，不会立即损坏状态；真实问题是
Documentation/locking/mutex-design.rst 明确禁止复制 mutex，且 lockdep 会把副本当成另一把锁，
一旦以后有别的路径共享这把锁，互斥就形同失效。报告把它列为“不应复制”是对的，
但不必说成当前已经在制造竞态——回复里按这个尺度表述。

### 5.3 VREF 通道暴露 SCALE 语义上不成立（可选）

`m5ioe1_iio_channels[]`（`m5ioe1.c:833-840`）给 VREF 通道也套了 `IIO_VOLTAGE` +
`IIO_CHAN_INFO_SCALE`，于是 `in_voltage5_scale` 会给出 `3388/4096`。但 VREF 通道的 raw
本身就是 mV（3388），再乘 0.827 mV/LSB 是量纲错误。可以让该通道只保留 RAW。

## 6. 证据等级

- 代码层验证（code-level verification）：根因、行号、修复效果均在 `a3fd3e8` 上可复现，
  harness 运行的是真实驱动源码，但内核/regmap/IIO 是桩。
- 硬件验证：作者已提供，本机 `NOT RUN`（无 CardputerZero）。
- 虚拟设备验证：`NOT RUN`，profile 不可创建。

## 7. 未覆盖项与风险

- 未编译真实内核模块（无头文件、docker 不可用），`-Werror`/`W=1` 结果未知。
- 锁语义未实测，5.2 的结论按内核文档推断。
- I2C 时序、转换耗时、regmap 缓存行为未建模；ADC 数据由桩给定。
- 5.1 的“瞬时读到 0”是否在实机发生未验证，属于防御性建议，不是已观测缺陷；
  作者 patch 未包含该兜底，5.1 仍然成立。
