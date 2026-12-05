# EDC Book 3.2.1 在 PaperDIY 启动 0.165 s 停在未实现的 PIE `ee.ldxq.32`

- 日期：`2026-12-05`
- 结果：`PARTIAL`（归因完成并提 issue；物理设备与 ELF 符号化 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5agent/m5stack-esp-emulator#426](https://github.com/m5agent/m5stack-esp-emulator/issues/426)
- 固件：阅读卡片 / EDC Book 3.2.1（version id `2129205449788796930`），`edcbook_3.2.1_5b3328d2d91d0cc1d7458fbb.bin`，16,777,216 B，
  SHA-256 `4d0d1cb8be62c90576a98bedc1a48f112fe93d296ce89d570d7f08f3d5e3412d`
- 环境：esp32sim 原生后端（board `m5stack-paperdiy`，commit `28f532aa`，binary SHA-256 `d720fafe…5837`，
  `esp32s3_rev0_rom.elf` `c0ce0f33…4cfd`，16 MiB flash / 8 MiB PSRAM），固件审查任务 `job-53b23ff28679`

## 结论

该固件在 PaperDIY 虚拟设备上正常走完 ROM 与二级 bootloader、解析分区并加载 app0，随后在 app 启动约
0.165 s（模拟时间）第一次执行 `ee.ldxq.32` 时，模拟器以 `Stop::Unimplemented` 主动结束，进程返回 0；
审查会话记为 `failed`，`error_code=E_SIM_STARTUP_FAILED`，没有首帧。

故障地址 `0x420e93cc` 位于 app0 segment 2（load `0x42000020`，len `0x24a384`）内，4 字节为
`0xe0723d4e`，与模拟器打印的 raw 完全一致。按段首反汇编，该地址在一个 `entry` 函数内的 `loopnez`
循环体中，前后是 `ee.vld.128.ip` / `ee.vzip.8` / 8 条不同 `sel4`/`sel8` 组合的 `ee.ldxq.32` /
`ee.vunzip.16` / `ee.vmulas.u16.accx` 组成的规整 PIE 内核，不是跳入数据段。

模型侧 `ee.ldxq.32` 表项是 `Kind::Unimpl`，执行时直接返回 `Trap::Unimplemented`；同一行在 `main`
仍未实现。因此归因为 **esp32sim 的 Xtensa LX7 PIE 索引向量加载未实现**，不是固件 panic、不是镜像/
分区解析、不是启动竞态。固件在 0.165 s 之后的行为 `NOT EVALUATED`。已提交 issue #426。

## 关键证据

- 运行：审查会话 `job-53b23ff28679`（session id 的 SHA-256 见 `run.json`）在 `running` 后 0.574 s
  收到 `process_exited returncode=0`；`crash-diagnostics.json` 无 panic、无 core dump、
  `repeated_resets=false`；`last_frame_available=false`。
- 串口：ROM / 二级 bootloader 正常，识别 `nvs`、`otadata`、`app0`、`font`、`coredump`、`crashlog`、
  `spiffs` 分区，`Loaded app from partition at offset 0x10000` 后没有任何应用日志。
- 运行时 stderr：`[emu] stop: Unimplemented(1108251596, 3765583182)`，
  `[emu] unimplemented at 420e93cc : ee.ldxq.32 q2, q0, a4, 0, 6 0xe0723d4e (raw 0xe0723d4e)`。
- 独立复跑：使用审查运行时原 binary 与同一 BIN，默认 JIT 与 `--no-jit` 都停在同一 PC / 同一 raw，
  进程均返回 0；说明不是 JIT 误译。
- 模型：`xtensa-lx7/src/pie_table.rs` 第 44 行 `ee.ldxq.32` → `Kind::Unimpl`（commit `28f532aa`，
  `main` `62d99b74` 相同）；`xtensa-lx7/src/pie.rs` 第 293 行 `Kind::Unimpl` →
  `Trap::Unimplemented(cpu.pc, w)`。
- 文档对照：`docs/architecture.md` 声明 217 条 `ee.*` 编码都来自 TRM 且按 Operation 伪代码执行；
  `docs/roadmap.md` 第 8 条把剩余 PIE 工作列为 FFT / GPIO / s32 三组。`ee.ldxq.32` 不属于这三组，
  属于未登记的缺口。

## 文件

- `report.md`：完整报告（现象、复现、分析、期望、边界）
- `run.json`：结构化记录
- `evidence/facts.json`：本次判定的关键字段与哈希
- `evidence/repro-summary.txt`：原 binary 复跑命令与 stop 行（已去掉本机路径）
- `evidence/serial-summary.txt`：串口摘要（去重，保留 boot 与分区阶段）
- `evidence/disassembly.txt`：app 段映射与故障点附近反汇编（地址已换算为 VA）
- `evidence/session-summary.json`：审查会话与崩溃诊断摘要（不含路径/网络夹具字段）

## 未覆盖项

- 物理 PaperDIY 复验 `NOT RUN`：本机没有 PaperDIY DUT，无法确认该 PIE 例程在硅片上的结果。
- ELF 符号化 `NOT RUN`：审查任务 `elf_status=not_uploaded`，只能给出 PC 与段内偏移，不能给出函数名。
- 0.165 s 之后的固件行为 `NOT RUN`：首帧、显示、按键、存储、应用功能均未执行；网络 `NOT_USED`。
- `ee.stxq.32` `NOT RUN`：同一张表里它也是 `Kind::Unimpl`，但本次没有执行到，未验证。
- 其他 S3 板型 `NOT RUN`：PaperS3 / PaperMono 未跑同一 BIN；issue 中的回归要求只是期望，不是已执行结果。
