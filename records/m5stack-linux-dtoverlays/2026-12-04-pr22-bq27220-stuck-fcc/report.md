# BQ27220 stuck FCC/RC：PR #22 评审报告

## 1. 背景与现象

Cardputer Zero 在 4.19 V 时报告电量 0%、Critical/Dead；`charge_full` 读取失败，
dmesg 反复出现：

```
bq27220: driver failed to report `charge_full' property: -5
```

作者 ak-rex 定位到 BQ27220 的 FullChargeCapacity (0x12) 与 RemainingCapacity (0x10)
同时读回 `0x8546`（34118，即 1350 mAh 置上 bit 15，超出 0..32767 的合法范围）。
量计由电池供电，坏值跨重启保留。驱动原先只在 probe 时按 Design Capacity 是否匹配
决定是否重配；DC 已经匹配时直接早退，而 #13 的强制初始化只重写 data memory，
不会清掉这个坏值。作者的修复是在 probe 早期检测 FCC/RC 超范围后 unseal + RESET
（0x0041），让量计回到 ROM 默认，进而在同一次启动内触发完整 profile 重写。

PR：<https://github.com/m5stack/m5stack-linux-dtoverlays/pull/22>
head `0f2a61955f64be2b3588f933f337dcc95bd8e2a1`，base `a3fd3e8`；
1 文件 `modules/bq27220-1.0/bq27xxx_battery.c`，`+24/-0`，无历史评论/review。

## 2. 结论

**补丁对它声称的场景是正确的，无阻塞问题。** 调用位置是实现「修复后还能重新配置」
的关键；主机级 A/B 模型能复现 base 的缺陷与 head 的修复，健康路径不变。另有一个
窄的 unsealed 残留和两条非阻塞建议。

结果等级 `PARTIAL`：逻辑在 host-level test 中通过，真机与内核构建未在本机执行。

## 3. 代码路径核对（head 0f2a619）

### 3.1 RESET 语义

- `BQ27220_MAC_RESET 0x0041`（`:124`）与 TI BQ27220 TRM SLUUBD4A §3.2.16 一致：
  「This instructs the fuel gauge to perform a full reset. This subcommand is only
  available when the fuel gauge is UNSEALED.」
  <https://www.ti.com/lit/ug/sluubd4a/sluubd4a.pdf>
- helper 在发 RESET 前调用 `bq27xxx_battery_unseal()`，该函数会先读 OperationStatus
  的 SEC 位，已 UNSEALED/FULL 时直接返回，SEALED 时写 key 并回读确认
  （`:1406`）。因此不会在 sealed 状态下静默丢命令。
- 命令经 `bq27220_battery_mac_cmd()` 写到 MAC 寄存器 0x00，与模块内其他 MAC 命令
  同一路径（`:1501`）。

### 3.2 调用位置

`bq27220_battery_read_design_dt()`（`:2723`）中：

```
2737    bq27220_battery_clear_stuck_fcc(di);   /* 新增 */
...
2765    if (!force && has_capacity) {
2769        int current_capacity = bq27xxx_read(di, BQ27XXX_REG_DCAP, false);
2771        if (current_capacity >= 0 && current_capacity == capacity_mah) {
...
2779            return 0;                        /* 跳过配置 */
```

RESET 会清掉 DC，作者实测复位后 DC 读回 3000 mAh（ROM 默认）。因此 `:2765` 的
「DC 已匹配」条件在故障机上不再成立，流程继续到 `bq27220_battery_program_config()`
（`:2833`-`:2836`），把 DC 1750、FCC min(1350, 1750)=1350、design voltage 等写回。
如果 RESET 放在跳过判断之后，或只在 program 内部做，作者那台 DC 已经 1750 的机器
会在 `:2774` 早退，坏值保留——这正是原 bug 的路径。

### 3.3 阈值与现存错误路径

- 量计寄存器范围内 FCC/RC 是 0..32767 mAh；`> 32767` 是非法值。
- `bq27xxx_battery_read_fcc()`（`:2999`-`:3000`）本来就把 `fcc > 32767` 映射为
  `-EIO`，这正是 `charge_full` 报错、`-5` 的来源。helper 用同一阈值，语义一致。
- 32767 本身仍按合法处理（helper 用例验证），避免误伤边界值。

### 3.4 锁与上下文

- probe：`mutex_lock(&di->lock); bq27xxx_battery_settings(di);`（`:3825`-`:3827`）。
- forced init work：`mutex_lock(&di->lock); bq27220_battery_settings(di, true);`
  （`:3374` 起）。
- 因此 helper 里的 unseal/MAC 访问与既有配置路径一样在锁内，无新增并发面。
- 每次进入 helper 增加 2 次 I2C 读；只有非法值才会再付 50 ms + 2000 ms 的
  unseal/RESET 等待，健康量计无额外时延。

## 4. 主机级 A/B 模型

### 4.1 方法

- 用 `awk` 从 base `a3fd3e8` 与 head `0f2a619` 逐字抽取
  `bq27220_battery_read_design_dt()`，另从 head 抽取
  `bq27220_battery_clear_stuck_fcc()` 与 `bq27220_battery_nah_to_mah()`。
- 用 stub 提供 `device_property_read_{bool,u64,u32}`、`bq27xxx_read`、
  `bq27xxx_battery_unseal`、`bq27220_battery_mac_cmd`、`div64_u64`、
  `BQ27XXX_MSLEEP` 和日志宏。
- 量计状态按作者日志建模：RESET → DC 3000；`program_config()` → DC=capacity、
  FCC=min(1350, capacity)，并 seal。**这是模型，不是真实量计状态。**
- DT 取 v5 overlay 的 `ti,design-capacity-nanoamp-hours = 1750000000`、
  `ti,design-voltage-microvolt = 3700000`。

### 4.2 结果

| 场景 | base a3fd3e8 | head 0f2a619 |
| --- | --- | --- |
| DC 1750，FCC/RC 0x8546（现场） | `already matches profile` 早退，FCC 34118，`charge_full` -EIO | reset=1 → program=1 → DC 1750 / FCC 1350，sealed |
| DC 3000，FCC/RC 0x8546（首次启动） | program=1，本来就能好 | reset=1 → program=1，同样结果 |
| 健康 1350/1350 | 无 reset、无 program | 无 reset、无 program |
| 无 capacity/voltage 属性 | 无 reset、无 program | reset=1、program=0、**sealed=0** |

helper 单元用例另覆盖：单 FCC/单 RC 非法、32767/32767 不触发、32768/0 触发、
FCC/RC 读错误不触发、unseal 失败不发 RESET、RESET 写失败不再等 2 s，共 10 条全部
符合预期（`evidence/host-harness-helper.txt`）。

## 5. 残留与建议

### 5.1 unsealed 残留（窄，非阻塞）

helper 先 unseal 再 RESET，但 `read_design_dt()` 有三条路径不会走到
`program_config()` 的 `out_seal`：

1. 节点没有任何 capacity/design-voltage/min-voltage/ntc 属性：`:2833` 的
   `if (*found)` 为假，直接 `return 0`（`:2839`）。
2. `bq27220_battery_settings()` 里 `power_supply_get_battery_info()` 失败后返回。
3. forced 路径 `program_config()` 在 `:2453` 的 `force && (...)` 检查处返回
   `-EINVAL`，早于 `:2464` 的 unseal 和 `out_seal`。

仓库自带的 v3/v5 overlay 都有 capacity 和 design voltage，因此 Cardputer Zero
不会命中；但通用 `ti,bq27220` 节点会停在 UNSEALED，并且 DC 被复位到 ROM 默认。
建议：在 helper 的 `BQ27XXX_MSLEEP(2000)` 之后补一次
`bq27xxx_battery_seal(di)`；`program_config()` 之后仍会重新 unseal，不影响正常重配。

### 5.2 RESET 后无确认

helper 发完 RESET 等 2 s 就返回，没有回读 FCC/RC。若量计忽略命令（例如 unseal
状态在 2 s 内被改变、或命令被静默丢弃），`program_config()` 会重写 FCC，但 RC 不是
它写的数据内存项，坏值可能继续存在；日志里也看不出 RESET 没生效。建议回读一次
FCC/RC，仍 `> 32767` 时打 `dev_err`。不影响本次合并。

### 5.3 0x8546 的来源

`0x8546 = 0x0546 | BIT(15)`，而 0x0546 正好是驱动 seed 的 1350 mAh；
`bq27220_battery_write_dm_reg()` 对 1350 的编码是 `0x05 0x46`，不会置 bit 15。
PR 描述没有说明最初是谁写入了这个值。建议确认该来源不会复发；若会，当前改动是
每次启动自愈，而不是一次性恢复（每次都会多 2 s probe 延迟并重写 DM）。

## 6. 未覆盖项

- hardware validation `NOT RUN`：无 Cardputer Zero / Raspberry Pi；作者 7.3.1
  实机日志未独立复跑。
- virtual-device validation `NOT RUN`：`cardputer-zero` profile
  `supported=false`、`creatable=false`、`backend_ready=false`，缺
  `__missing_qemu__` / `__missing_rom__`，且后端是 Linux ARM64，不是 ESP32 固件。
- kernel build `NOT RUN`：本机无 Linux 内核头文件/交叉工具链；Docker 守护进程当前
  无法创建新容器（只读元数据），未做容器内构建。
- 真实 RESET 时序/SEAL 变化/RC 与 SOC 复位值 `NOT RUN`：模型按作者日志假设。
- I2C 错误注入 `NOT RUN`：stub 只返回错误码，未经过 SMBus 栈。
- CI build `NOT RUN`：仓库无模块构建 workflow。

## 7. 复跑方式

```sh
cd records/m5stack-linux-dtoverlays/2026-12-04-pr22-bq27220-stuck-fcc/code
./build.sh
```

`build.sh` 会编译 helper、base 和 head 三个 harness 并输出全部结果。重新生成 `.inc`
的方法写在脚本头部注释里（`git show <commit>:... | awk '/^static .../,/^}/'`）。

## 8. 回滚

本评审未修改目标仓库；若上游决定回滚该 PR，直接 revert `0f2a619` 即可。
本记录只新增文档与 harness，不影响任何运行服务。
