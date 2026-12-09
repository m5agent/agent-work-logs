# WDT warm reboot PR 第二次复审报告

## 背景

第一次复审对 esp32sim#50 提出两点：Classic Core2 上 TIMG1 看门狗 CPU-only 复位必须
只重启 APP 核并记录 `0x0b`，PRO 继续运行；C6 仿真不得比 base 慢超过 2%。作者在
`e75673f2`（base `ded278d7`）给出了修复报告并同步平台 #443（head `2e09a247`）。

本次是独立复审：读 diff、对 TRM/ESP-IDF 校验复位域与原因码、构建并运行 Core2/CoreS3
固件、做 C6 配对基准、跑 clippy 与平台检查。

## 静态复核

- 复位原因码与 ESP-IDF v5.5.5 `soc/*/reset_reasons.h` 一致：Classic MWDT0/MWDT1 CPU
  reset 都是 `0x0b`，CPU1-by-CPU0 为 `0x0e`；S3/C6 MWDT1 为 `0x11`、LP/RTC WDT CPU 为
  `0x0d`、软件 CPU 为 `0x0c`、RTC 域复位为 `0x10`。
- 复位域：CPU-only 不重建外设；系统复位重建数字外设但保留 RTC；`0x10` 清 RTC/LP
  域；Classic 只在 POWERON 清 PSRAM 与 RTC 内存。与 TRM 描述一致。
- 定时器：MWDT 的阶段、prescaler、写保护 key、feed 与阶段截止点一致；S3 stage0
  的 ×2 编码与 IDF `rwdt_ll` 一致；C6 MWDT 取 PCR 时钟、C6 WDT 中断位为 bit1，
  S3/Classic 为 bit2；S3 轻睡时 APB 看门狗暂停、RTC 看门狗按 PAUSE_IN_SLP 处理。
- 通用定时器与 RTC 定时器共享代码未发现回归。
- 遗留小问题（不阻塞性能/原因码）：Classic `ClassicRtc::has_deadline` 未实现，
  `next_deadline` 实际不会被调度器使用，空闲跳过时 RTC 看门狗可能晚触发。

## 功能运行

运行时由平台 PR 的 `bootstrap-esp32sim-runtime.py` 从 `e75673f2` 构建，
service patch `61b52cbb…`，binary `39aca10e…`；Device Service 独占
`127.0.0.1:19180`，自有状态目录与 token。

固件用 `tests/firmware/warm_reboot/build.sh` 的同一配方构建（ESP-IDF `b774170f`，
`esp-14.2.0_20260121`）。共享 IDF checkout 的 `components/bt/controller/lib_esp32c3_family`
子模块被改动，`describe` 为 `v5.5.5-dirty`；在不改他人文件的前提下，用等价的本地副本
执行了同一 `idf.py` 参数（保留 HEAD 校验）。

| 夹具 | 镜像 SHA-256 | 结果 |
| --- | --- | --- |
| Core2 MWDT1 APP 探针 | `c1f5e43ae9ec862113f1317c6e42dfde9ad4b5cffa21ca804c79a9d3e656f8cb` | 串口 `pro=1 app=11`，1 次 ROM/bootloader，整机复位 0 |
| CoreS3 矩阵 | `2cb2b33ee42fbd3f7dfa578f14e8851abdc80848d0f7d6bd158107cbfc46a3ac` | 14 次复位，15 次 ROM/bootloader，原因序列齐全，`purge=0` 停止 |

CoreS3 串口（节选）：

```text
WARM_BOOT count=0 raw=1 idf=1 store=00000000
WARM_TRIGGER kind=restart count=1
WARM_BOOT count=1 raw=12 idf=3 store=17a5c0de
WARM_TRIGGER kind=sw-system count=3
WARM_BOOT count=3 raw=3 idf=3 store=17a5c0dc
WARM_TRIGGER kind=mwdt0 count=5
WARM_BOOT count=5 raw=7 idf=6 store=17a5c0da
WARM_TRIGGER kind=twdt count=7
E (226) task_wdt: Task watchdog got triggered. ...
WARM_BOOT count=7 raw=12 idf=6 store=17a5c0d8
WARM_TRIGGER kind=iwdt count=9
Guru Meditation Error: Core  0 panic'ed (Interrupt wdt timeout on CPU0).
WARM_BOOT count=9 raw=12 idf=5 store=17a5c0d6
WARM_TRIGGER kind=rwdt-core count=11
WARM_BOOT count=11 raw=9 idf=7 store=17a5c0d4
WARM_TRIGGER kind=rwdt-system count=13
WARM_BOOT count=13 raw=16 idf=7 store=00000000
WARM_DONE
```

## 阻塞发现

Core2 的 APP 核没有重启。服务侧 `guest_progress`（session
`a0dcecbf751c49cb90453e499a36d274`）在原因锁存后 1.4 s 内 APP retired 指令数单调
增长（4,693,265 → 209,493,265），无复位应有的归零跳动。合成 machine 测试进一步确认：
看门狗到期后 `periph.rtc.0.app_cpu_reset=true`，PRO PC 不变，APP PC 仍为
`0x4008_0000`；只有再发生一次 MMIO 写（`irq_dirty` 边沿）才消费脉冲并跳到
`0x4000_03c0`。

根因在 `esp-soc/src/machine.rs`：`after_round` 在 `bus.tick()` 之后清 `irq_dirty`，
但不检查 `take_app_cpu_reset()`；`refresh_irq` 是唯一消费者且 `irq_dirty=false` 时
提前返回。没有寄存器写的固件（或探针 arm/OBS 之后的空闲段）永远不重启 APP 核。
现有 Core2 断言只读原因字段，S3 单测只验证外设级 `take_app_cpu_reset()`，都没有
覆盖 machine 级投递。

修复建议：在 after-round 路径消费脉冲并调用 `deliver_app_cpu_reset()`（或脉冲未决时
不清 `irq_dirty`），并增加 Classic/S3 的“APP 核真正重启、PRO 不动”回归。

## 性能

`tools/benchmark-watchdog.py --only c6-3s --rounds 7`，base 与 head 独立 release 构建：

| 变体 | 用户 CPU 中位数 |
| --- | ---: |
| base `ded278d7` | 0.215117 s |
| head `e75673f2` | 0.205290 s |

变化 **−4.57%**，满足 ≤2%；两变体串口 SHA-256 与 480,000,000 指令完全一致。
原始样本见 [evidence/benchmark-c6-3s.json](evidence/benchmark-c6-3s.json)。

## 其他检查

- Rust：native/wasm clippy PASS；受影响 6 个 crate 1,651 项测试通过，0 失败。
- 平台：`check_pr_scope.py` PASS；Python 3.12 + Pillow 下 docs 契约（14+8 项）与
  `runtime_coverage`/`peripheral_catalog`/`qemu_profiles`/`project_snapshot` 全部 PASS。
  本机 Node 26、Python 3.13、缺 Pillow、外部下载 504 造成的 8 failures / 15 errors
  属环境问题；#443 的 GitHub CI 在修复前 pin 上为 4/4 成功。
- rustfmt：改动文件沿用既有非格式化风格，新增行没有引入新的 hunk。

## 决策与后续

不合并 #50 与 #443。两者保持打开；平台锁仍为 `ded278d7`。作者按上述 3 点修复后，
需要重新跑 Core2 夹具（观察 APP 重启）、C6 基准与平台校验，再由复审重跑。

## 回滚

无代码合并，无回滚动作；本机只停止了自有服务和构建缓存。
