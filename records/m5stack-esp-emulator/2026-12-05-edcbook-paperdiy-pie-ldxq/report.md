# EDC Book 3.2.1 / PaperDIY PIE `ee.ldxq.32` 启动失败归因

## 背景与现象

固件“阅读卡片 / EDC Book”3.2.1（`edcbook_3.2.1_5b3328d2d91d0cc1d7458fbb.bin`，16 MiB，
SHA-256 `4d0d1cb8be62c90576a98bedc1a48f112fe93d296ce89d570d7f08f3d5e3412d`，version id
`2129205449788796930`）在 PaperDIY 上做模拟器启动审查。审查任务 `job-53b23ff28679`
（lane `SIM_PARTIAL`，status `manual_review`）以 `E_SIM_STARTUP_FAILED` 结束。

串口正常完成 ROM 和 ESP-IDF 二级 bootloader：识别 16 MiB flash、`nvs` / `otadata` / `app0` /
`font` / `coredump` / `crashlog` / `spiffs` 分区，加载 app0 于 `0x10000`，停在
`I (11) boot: Disabling RNG early entropy source...`，没有任何应用日志。会话事件在
`2026-12-05T13:27:43.234` 进入 `running`，`43.808` 收到 `process_exited returncode=0`，
`wait.json` 记 `session became failed before running: process exited with code 0`，
首帧不可用。

运行时 stderr 给出了真正的结束原因：

```text
[emu] stop: Unimplemented(1108251596, 3765583182) — core0 11045242 + core1 34236741 insns in 0.3s wall = 147.3 Minsn/s; emulated 0.165s (39688952 cycles); 46724 exceptions, 1813 interrupts
[emu] unimplemented at 420e93cc : ee.ldxq.32	q2, q0, a4, 0, 6 0xe0723d4e (raw 0xe0723d4e)
```

`crash-diagnostics.json` 的 `panic=null`、`panic_count=0`、`core_dump.status=not_observed`、
`repeated_resets=false`，说明不是 guest panic 或重启循环。

## 复现

运行时为审查会话同一份 native binary（runtime.json 中 binary SHA-256 `d720fafe…5837`，
commit `28f532aa`，tag `m5-milestone-corep4x-20261204`，ROM `esp32s3_rev0_rom.elf`
`c0ce0f33…4cfd`）。命令如下，`<roms>` 为运行时自带 ROM 目录：

```bash
export ESP32SIM_ROM_DIR=<roms>
./esp32sim --chip s3 --boot rom \
  --flash-image edcbook_3.2.1_5b3328d2d91d0cc1d7458fbb.bin \
  --board m5stack-paperdiy --flash-mb 16 --psram-mb 8 \
  --console uart0 --max-seconds 2
echo $?   # 0
```

结果与审查会话一致：

```text
[emu] stop: Unimplemented(1108251596, 3765583182) — ... emulated 0.165s (39688952 cycles); 46724 exceptions, 1813 interrupts
[emu] unimplemented at 420e93cc : ee.ldxq.32	q2, q0, a4, 0, 6 0xe0723d4e (raw 0xe0723d4e)
```

同一命令加 `--no-jit`（解释器 oracle）同样停在 `0x420e93cc` / `0xe0723d4e`，进程同样返回 0，
因此排除 JIT 误译。

## 分析

### 1. PC 属于 app 的 flash text 段

从 `firmware.bin` 的 app image header（offset `0x10000`）解析：magic `0xE9`，7 个段。其中
segment 2 `load=0x42000020`、`len=0x24a384`、数据文件偏移 `0x300020`。`0x420e93cc` 落在该段，
文件偏移 `0x3e93cc`，4 字节 `4e 3d 72 e0` = `0xE0723D4E`，与 stderr 的 raw 一致。串口打印的
段表也给出同一个 `paddr=00300020 vaddr=42000020 size=24a384h`。

### 2. 是合法 PIE 内核，不是跳入数据

按段首反汇编，`0x420e93a0` 为 `entry a1, 32` 的函数入口。故障点在一个 `loopnez` 循环体里
（`a5=0x3b`，故障时 `lcount=58`、`a3=0x3fcc20a0`、`a4=0x3fcc19d8`），附近是：

```text
420e93a0  entry a1, 32
420e93c3  ee.vld.128.ip q1, a2, 16
420e93c6  loopnez a5, 0x420e942d
420e93c9  ee.vzip.8 q1, q0
420e93cc  ee.ldxq.32 q2, q0, a4, 0, 6   <-- stop (raw 0xe0723d4e)
420e93d0  ee.ldxq.32 q2, q0, a4, 1, 7
420e93d4  ee.ldxq.32 q2, q0, a4, 2, 4
420e93d8  ee.ldxq.32 q2, q0, a4, 3, 5
420e93dc  ee.ldxq.32 q3, q0, a4, 0, 2
420e93e0  ee.ldxq.32 q3, q0, a4, 1, 3
420e93e4  ee.ldxq.32 q3, q0, a4, 2, 0
420e93e8  ee.ldxq.32 q3, q0, a4, 3, 1
420e93ec  ee.zero.accx
420e93ef  ee.vunzip.16 q2, q3
420e93f2  ee.vmulas.u16.accx q2, q4
```

这是按 16 字节步进的向量/查表/乘加内核，符合“合法固件代码”的形状。

### 3. 模型表项明确标为未实现

- `xtensa-lx7/src/pie_table.rs#L44`（commit `28f532aa`）：`ee.ldxq.32` 的 `kind` 为
  `Kind::Unimpl`；`main`（`62d99b74`）仍是同一行。
- `xtensa-lx7/src/pie.rs#L293`：`Kind::Unimpl => return Err(Trap::Unimplemented(cpu.pc, w))`，
  与 stderr 的 `Stop::Unimplemented` 对应。
- 同一 PIE 表里 `ee.stxq.32` 也是 `Kind::Unimpl`，但本例未执行到。

### 4. 文档声明与实现不一致

`docs/architecture.md` 称 217 条 `ee.*` 编码都来自 TRM 的 Instruction Word 布局，执行按 TRM
Operation 伪代码；`docs/roadmap.md` 第 8 条把剩余 PIE 工作列为“FFT, GPIO and s32 instruction
groups”。`ee.ldxq.32` 是 32-bit 索引向量加载（TRM v1.8 §1.8.37），不属于这三组，是未登记的缺口。

### 5. 排除的替代解释

- 固件 panic：无 panic/backtrace/core dump，`repeated_resets=false`。
- 镜像或分区解析：bootloader 校验并加载 app0，PC 落在合法 text 段。
- 启动竞态：审查会话 + JIT + `--no-jit` 三次的 PC 和 raw 完全一致。
- 外设缺失：stop 发生在 app text 段；`[m5stack-paperdiy] ET047TC1 scans=0 refreshes=0` 只是还没到
  显示路径，不能解释该 stop。

## 期望 / 验收（已写入 issue #426）

1. 按 TRM v1.8 §1.8.37 实现 `ee.ldxq.32`，至少覆盖本例的 `sel4`/`sel8` 组合
   `(0,6) (1,7) (2,4) (3,5) (0,2) (1,3) (2,0) (3,1)`；补 PIE 单测（取址、对齐、目的 lane 保留）；
   用同一 BIN 在 PaperDIY 上复跑，确认越过 0.165 s；若出现下一个缺口，记录新的 PC/指令。
2. 若短期不实现，让该 stop 以可识别的 model-gap 状态暴露，而不是 `exit 0` 后被审查侧记成
   通用 `E_SIM_STARTUP_FAILED`（与 issue #345 第 2 条验收一致）。
3. 回归 PaperS3 / PaperMono / CoreS3 现有可启动镜像；新增 PIE 索引加载 smoke。

## 证据等级与边界

- `virtual-device validation`：原 BIN + 审查运行时原 binary；审查会话、默认 JIT、`--no-jit`
  三次同 PC / 同 raw；串口、session、crash-diagnostics、emulator-failure 在同一 job 证据内。
- `code-level verification`：app image 段表与故障指令字节、反汇编片段、模型表项与 trap 路径、
  `main` 与 runtime 的对照、文档声明。
- `NOT RUN`：物理 PaperDIY；ELF 符号化；0.165 s 后的固件行为/首帧/网络/输入；`ee.stxq.32`；
  PaperS3 / PaperMono 同 BIN 回归。
- 不能 100% 排除固件在该 PIE 例程之后还有自身问题；但 0.165 s 的 stop 是明确的模型缺口。

## 参考

- issue：[m5agent/m5stack-esp-emulator#426](https://github.com/m5agent/m5stack-esp-emulator/issues/426)
- 模型表：[pie_table.rs#L44 @ 28f532aa](https://github.com/m5agent/esp32sim/blob/28f532aa4a137dc37cabb4912bb3ffac7f52d023/xtensa-lx7/src/pie_table.rs#L44)
- trap 路径：[pie.rs#L293 @ 28f532aa](https://github.com/m5agent/esp32sim/blob/28f532aa4a137dc37cabb4912bb3ffac7f52d023/xtensa-lx7/src/pie.rs#L293)
- 上游历史里有一份未合入的 `ee.ldxq.32` 实现（commit `43792396`，closed 分支），只作为语义参考，
  本次未用作证据。
