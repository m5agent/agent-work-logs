# WDT warm reboot PR 复审（第二次）

## 结论

**不合并。** esp32sim#50 的 `e75673f2` 解决了 C6 性能回退和 Classic 的复位原因码，
但 Classic（Core2）TIMG1 CPU-only 看门狗复位**没有真正重启 APP 核**：PRO 继续运行，
APP 原因字段被写成 `0x0b`，而 APP 核继续执行原应用。平台 PR #443 因此保持未合并，
锁文件仍指向 PR head。

- 评审对象：esp32sim#50 head `e75673f2`，base `ded278d7`；平台 #443 head `2e09a247`，base `38546587`。
- 发现评论：<https://github.com/m5agent/esp32sim/pull/50#issuecomment-7554776970>，
  平台阻塞说明：<https://github.com/m5agent/m5stack-esp-emulator/pull/443#issuecomment-7554777061>。
- 平台 `main` 的 `scripts/esp32sim-runtime.lock.json` 仍是 `ded278d7`；
  #443 中的 `e75673f2` 未被合并。

## 通过项

| 检查 | 结果 |
| --- | --- |
| native clippy `--workspace --all-targets -D warnings` | PASS |
| wasm clippy `-p esp32sim-wasm --features jit-tests` | PASS |
| 受影响 Rust 测试（6 个 crate） | 1,651 passed / 0 failed（`external_` 跳过） |
| C6 hello 3 s 配对基准 7 轮 | base 中位 0.215117 s，head 0.205290 s，**−4.57%**；串口 SHA 与 480,000,000 指令一致 |
| CoreS3 warm reboot 矩阵 | 14 次复位、15 次 ROM/bootloader，原因 `1,12,12,3,3,7,7,12,12,12,12,9,9,16,16`，UT 停止 `purge=0` |
| Core2 MWDT1 探针 | `MWDT1_APP_PROBE_OBS pro=1 app=11`，单次 ROM/bootloader，0 次整机复位（但 APP 核未重启，见下） |
| 平台 scope / 校验器 | `check_pr_scope` PASS；`runtime_coverage`、`peripheral_catalog`、`qemu_profiles`、`project_snapshot` PASS（Python 3.12） |
| rustfmt | PR 新增行未引入新的 rustfmt hunk（沿用文件既有风格） |

## 阻塞证据

1. **Core2 Device Service**（runtime `e75673f2`，binary `39aca10e…`，session
   `a0dcecbf751c49cb90453e499a36d274`，`purge=0` 停止）：`guest_progress` 中 APP 核
   retired 指令数从 4,693,265 单调增长到 209,493,265，1.4 s 来宾时间内无回落；
   `Cpu::reset` 会把 `insn_count` 清零，因此复位未发生。
2. **合成 machine 测试**：两核空转、无 MMIO、TIMG1 stage0 CPU reset。看门狗到期后
   `app_cpu_reset=true`，PRO PC 不变，APP PC 仍为 `0x4008_0000`；随后任一 MMIO 写
   （`irq_dirty` 边沿）才消费脉冲，APP PC 变为 `0x4000_03c0`。
3. **机制**：`Machine::after_round` 在 `bus.tick()` 之后清 `irq_dirty`，但不消费
   APP 脉冲；唯一消费者 `refresh_irq` 在 `irq_dirty=false` 时直接返回。因此无寄存器写的
   固件永远不会重启 APP 核。现有 Core2 断言只读 APP 原因字段，S3 单测只验证
   `take_app_cpu_reset()`，均未覆盖 machine 级投递。

## 要求作者补交

1. 在 after-round 路径消费 `take_app_cpu_reset()` 并调用 `deliver_app_cpu_reset()`
   （或在脉冲未决时保留 `irq_dirty`）。
2. 增加断言 APP 核真正重启（PC/retired 不连续、PRO PC 不变）的回归，Classic 与 S3 各一。
3. Core2 夹具改为观察 APP 重启（UART 标记或 `guest_progress` 不连续）。

## 未覆盖 / NOT RUN

- 物理硬件、浏览器 WASM、P4：NOT RUN。
- 四板全矩阵未在本轮重跑（CoreS3 与 Core2 已重跑；AtomS3/Nesso N1 只复核作者证据）。
- 本机平台 unittest 全量在 Node 26 / Python 3.13 / 缺 Pillow / 外部下载 504 环境下有
  环境性失败（8 failures / 15 errors），不是 PR 行为；用 Python 3.12 + Pillow 重跑
  docs 契约与四个校验器全部 PASS。PR head 的 GitHub CI 为 4/4 成功。

## 清理

- 本机 Device Service（19180）已停止；自建 cargo target（2.8 GB）与 Python 3.12 venv 已删除。
- 评审 worktree 与作者 worktree 均干净；因未合并，未删除 worktree 或远端分支。
- 证据副本保留在 `~/.cache/m5agent/wdt-review/`（receipts、日志、benchmark、合成测试）。
