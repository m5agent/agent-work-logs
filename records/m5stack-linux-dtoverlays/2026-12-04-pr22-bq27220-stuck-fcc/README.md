# m5stack/m5stack-linux-dtoverlays #22：BQ27220 FCC/RC 停在 0x8546 时按 RESET 恢复

- 日期：`2026-12-04`
- 结果：`PARTIAL`（补丁逻辑与调用位置在主机级 A/B 模型中成立；真机、内核构建未跑；发现一个窄的 unsealed 残留）
- 工作类型：`pr_review`
- 条目：[m5stack/m5stack-linux-dtoverlays#22](https://github.com/m5stack/m5stack-linux-dtoverlays/pull/22)
  「bq27220: reset the gauge when FCC/RemainingCapacity is stuck invalid」，
  作者 ak-rex（外部贡献者），英文，OPEN，无历史评论，无 review
- 源码：PR head `0f2a61955f64be2b3588f933f337dcc95bd8e2a1`，base `main`
  `a3fd3e83c0247e16e194e7e40f7fc1f5be933dd4`；1 文件，`+24/-0`，单 commit
- 环境：macOS arm64；本机无 Cardputer Zero 硬件；本地 Device Service 的
  `cardputer-zero` profile 不可创建（`backend_ready=false`、`creatable=false`，
  `__missing_qemu__` / `__missing_rom__`，Linux ARM64 后端）；无 Linux 内核头文件/
  工具链，无法重建模块；仓库 CI 只有 WeCom digest 转发，没有模块构建任务
- 证据等级：**host-level test + code-level verification**
- 已发布回复：<https://github.com/m5stack/m5stack-linux-dtoverlays/pull/22#issuecomment-7394293624>
  （1 条，英文；PR 仍 OPEN，未 close、未 push 上游、未改他人代码）

## 结论

补丁对作者描述的故障是正确且必要的，无阻塞问题。

1. `bq27220_battery_clear_stuck_fcc()` 在 probe 读取 FCC/RC 后，对 `> 32767` 的值
   先 unseal 再发 `RESET`（0x0041），与 TI SLUUBD4A §3.2.16「full reset，仅
   UNSEALED 可用」一致；`bq27xxx_battery_unseal()` 会先确认 SEC 状态。
2. 调用点放在 `bq27220_battery_read_design_dt()` 的
   「Design Capacity 已匹配就跳过」之前（`:2737` vs `:2765`）是关键：RESET 后
   DC 回到 ROM 默认 3000 mAh，跳过判断失效，同一次启动内会重新写入 DC 1750 /
   FCC 1350。若放在跳过判断之后，作者那台 DC 已经 1750 的机器会直接早退，
   故障不会被修复。
3. 主机级 A/B 模型复现了 base 的缺陷与 head 的修复：base 在 DC=1750、FCC=0x8546
   时走「already matches profile」早退，FCC 保持 34118（`charge_full` 因此
   `-EIO`）；head 变为 reset → DC 3000 → program → DC 1750 / FCC 1350。
   健康量计（1350/1350）两版都不 reset、不重编程。
4. 残留（窄、非阻塞）：helper unseal 后，若 `read_design_dt()` 没有走到
   `program_config()`，量计会停在 UNSEALED。触发条件是节点没有任何
   capacity/voltage 属性、`power_supply_get_battery_info()` 失败，或 forced 路径
   在 `out_seal` 之前返回 `-EINVAL`。仓库自带的 v3/v5 overlay 都有 capacity +
   design voltage，因此 Cardputer Zero 不受影响。建议在 helper 的 2 s 等待后
   补一次 seal。
5. 另外两条非阻塞建议：RESET 后没有回读确认；以及 0x8546 的原始写入者未说明
   （0x8546 = 1350 | BIT(15)，而驱动的 DM 写入把 1350 编码成 0x0546），值得确认
   不会复发，否则每次启动都会自愈一次。

## 关键证据

- `evidence/host-harness-helper.txt`：10 条 helper 用例（健康、0x8546、单寄存器、
  32767/32768 边界、I2C 错误、unseal 失败、RESET 写失败）的调用顺序、sleep 与
  warn 计数，10/10 通过。
- `evidence/host-harness-ab-base.txt`：base `a3fd3e8` 的 probe 路径模型输出
  （字段场景 FCC 保持 34118）。
- `evidence/host-harness-ab-patched.txt`：head `0f2a619` 的输出（reset → program →
  FCC 1350），以及 no-props 场景下 `sealed=0` 的残留证据。
- `code/`：可重建的 harness（`code/build.sh`）；`.inc` 为从两个 commit 逐字抽取的
  函数体。
- `evidence/pr-metadata.json.txt`、`evidence/pr-diff.txt`、`evidence/pr-scope.txt`：
  PR 状态、正文、diff、scope。
- `evidence/local-profile-summary.txt`：`cardputer-zero` profile 的只读字段摘要
  （已去掉内网端点）。
- `patches/0001-bq27220-stuck-fcc.patch`：PR 原始提交，已在 base `a3fd3e8` 上
  `git apply --check` 通过。

## 未覆盖项

- hardware validation：`NOT RUN`。本机无 Cardputer Zero / Raspberry Pi；
  作者的 7.3.1 实机日志是唯一真机证据，未独立复跑。
- virtual-device validation：`NOT RUN`。`cardputer-zero` profile 不可创建，
  缺 QEMU/ROM，且这是 Linux I2C 驱动，不是 ESP32 固件路径。
- 内核模块构建（`W=1`，arm64）：`NOT RUN`。本机无 Linux 内核头文件/工具链。
- 真实 RESET 时序与量计状态：`NOT RUN`。模型只按作者日志假设 RESET 后 DC=3000；
  2 s 是否总够、RESET 是否改变 SEAL 状态、复位后 RC/SOC 的具体值未测。
- I2C/SMBus 错误注入：`NOT RUN`。stub 只模拟返回码，没有走真实总线栈。
- CI build：`NOT RUN`。仓库只有 WeCom digest workflow，无模块构建 job。

## 文件

- `report.md`：完整评审、代码路径核对、A/B 模型假设与残留分析
- `run.json`：机器可读记录
- `code/`：可重建的主机级 harness 与两版函数体
- `evidence/`：harness 输出、PR 元数据、本地 profile 摘要
- `patches/`：PR 原始提交
