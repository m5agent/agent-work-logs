# m5stack/m5stack-linux-dtoverlays #21：M5IOE1 IIO 首次读取 voltage scale 为 0

- 日期：`2026-12-02`
- 结果：`PASS`（代码层根因与修复效果；实机未复跑）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21（作者 OyczE，2026-12-02T12:56:48Z）
- 源码版本：`m5stack/m5stack-linux-dtoverlays` @ `a3fd3e83c0247e16e194e7e40f7fc1f5be933dd4`（`main`，2026-11-19）
- 驱动：`modules/m5ioe1-1.0/m5ioe1.c`（1452 行，sha256 `31205081…f9b3`）
- 环境：macOS arm64；无 Cardputer Zero 实机；Device Service `cardputer-zero` 不可创建；无 Linux 内核头文件；docker daemon 不可用
- 已发布回复：[issue #21 comment 7346283830](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7346283830)（2026-12-02T13:03:23Z，1 条英文；issue 保持 OPEN，未 push 上游）
- 作者并行补充：[comment 7346197981](https://github.com/m5stack/m5stack-linux-dtoverlays/issues/21#issuecomment-7346197981)（2026-12-02T12:59:56Z）附
  `0002-m5ioe1-iio-share-parent-state.patch`，已核对其产物与本轮 harness 验证的改写**逐字节一致**

## 结论

报告的现象、根因与修复方向都成立，本机在 `a3fd3e8` 上独立复现并确认：

- `m5ioe1_adc_setup()` 在 `m5ioe1.c:850-855` 用 `devm_iio_device_alloc(dev, sizeof(*priv))` +
  `*priv = *m5ioe1` 把父对象整体复制给 IIO 私有区，而父对象自己的 `vref_mv` 到
  `m5ioe1.c:875` 才由 `REF_VOLT_L/H` 赋值——复制发生在赋值之前，IIO 副本的 `vref_mv` 恒为 0。
- `m5ioe1_iio_read_raw()` 在 `m5ioe1.c:792` 取的就是这个副本，`IIO_CHAN_INFO_SCALE`
  在 `m5ioe1.c:805-807` 返回 `副本 vref_mv / 2^12` → 首次读 `in_voltage0_scale` 为 `0.000000000`。
- 读 VREF 通道时 `m5ioe1.c:721-722` 把读到的 mV 写回**同一个副本**，副本由此变成 3388，
  于是后续 scale 变成 `3388/4096 = 0.8271484375`——这与报告中的“副作用”完全对上。
- 按报告提出的 wrapper 方案改写后，第一次读 scale 即 `0.827148438`，且读 VREF 后不再变化。

另外发现一处报告未提的残留缺口：`m5ioe1.c:721-722` 的运行时 VREF 分支没有
`m5ioe1.c:876-877` 那样的 0 值兜底，VREF 读到 0 会把 scale 重新打回 0（harness 已复现），
建议一并加守卫。

## 关键证据

- 宿主 harness 编译**真实驱动源码**（kernel/regmap/IIO API 打桩）：
  - 原样：`evidence/host-harness-stock.txt` —— `2424 / 0.000000000 / 3388 / 0.827148438`，与 issue 完全一致
  - 应用报告方案：`evidence/host-harness-proposed-fix.txt` —— 首次即 `0.827148438`
  - 桩里 `parent->vref_mv=3388` 而 `iio_copy->vref_mv=0`、`same_object=0`，直接证明“副本拿不到父对象的值”
- 复现：`code/run.sh`（`build.sh` 编两个二进制）
- patch（报告方案，供对照）：`patches/0001-iio-hold-parent-pointer.patch`
- 作者 patch 交叉核对：`evidence/author-patch-crosscheck.txt` —— 在 `a3fd3e8` 上 `git apply` 通过，
  改出的 `m5ioe1.c` 与 harness 用的 `m5ioe1_patched.c` 相同（sha256 `7640c422…c6f4`），
  即本轮 harness 结果就是对该 patch 的验证；该 patch 未加运行时 0 值兜底
- 本机 profile：`evidence/local-profile-cardputer-zero.txt`
- 源码定点：`evidence/source-adc-setup.txt`、`source-iio-read-raw.txt`、`source-vref-branch.txt`

## 文件

- `report.md`：完整报告与逐条结论
- `run.json`：结构化记录
- `evidence/`：harness 原始输出、源码定点、版本、profile
- `patches/`：按报告方案改写的 patch（对照用，未提交上游）
- `code/`：harness、stub 头、驱动源码、构建与运行脚本

## 未覆盖项

- hardware validation `NOT RUN`：无 Cardputer Zero；作者实机的 PASS 结果采信但未独立复跑
- virtual-device validation `NOT RUN`：`cardputer-zero` profile `supported=false creatable=false
  backend_ready=false`（`__missing_qemu__`/`__missing_rom__`，features 全 false，`not an ESP32 firmware target`），
  且 IIO/regmap/互斥语义无法在无内核的模型里成立
- 内核编译 `NOT RUN`：无内核头文件，docker daemon 起不来（containerd 元数据目录只读）
- 并发/锁语义 `NOT RUN`：stub 的 `mutex_*` 是空实现；副本互斥锁的真实影响（lockdep、owner 追踪）
  只能按内核文档判定，未实测
- `0x16/0x17` ADC 数据寄存器与 VREF 寄存器由桩直接给定，真实 I2C 时序与转换耗时未建模
