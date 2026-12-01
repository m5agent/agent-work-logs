# Tab5 Overpass Satellite Tracker 1.0.0 illegal-instruction attribution

- 日期：`2026-12-01`
- 结果：`PARTIAL`（归因完成并提 issue；物理设备与 ELF 符号化 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5agent/m5stack-esp-emulator#345](https://github.com/m5agent/m5stack-esp-emulator/issues/345)
- 固件：Overpass Satellite Tracker 1.0.0（version id `2127651188479143938`），`overpass-tab5-1.0.0.bin`，16,690,368 B，
  SHA-256 `22796cb81f121d286b2ec2c73134770d72c4379e32b08d24a71f7ae0491c8dfe`
- 环境：esp32sim Tab5 后端（board `m5stack-tab5`，commit `3d84a44a`，binary SHA-256 `21f24fac…`，
  `esp32p4_rev0_rom.elf` `948f2c7d…`，16 MiB flash / 32 MiB PSRAM），固件审查任务 `job-1b784c0bb1ad`

## 结论

该固件在 Tab5 虚拟设备上启动约 1.1 s、打印 `[earth] texture mapped: 10529984 bytes at 0x40310000`
之后，稳定在同一条指令上触发 `Illegal instruction`（`MCAUSE=2`，`MEPC=0x40058b82`，`MTVAL=0x0e02a03b`），
重启后仍固定在同一 PC，共 3 次。该地址位于 app 的 flash 映射 text 段内，周围是按 16 B 一组推进的
SIMD 拷贝/填充循环；指令字使用 `0x3b` / `0x5f` 这两个在 RV32IMAFC 下保留的 opcode 空间。

esp32sim 的 P4 核心模型只启用 Xesploop（`Cpu::new_esp32p4()` 的 `isa_ext = ISA_HWLP`），
仓库文档明确写着 "Xesppie decodes as illegal"，roadmap 也把 Xesppie 列为未实现。因此本次失败归因为
**模拟器 P4 Xesppie（SIMD）指令未建模**，而不是固件在虚拟设备上的合法崩溃；已提交 issue #345，
建议实现 Xesppie 子集，或把 Tab5/P4 的 Xesppie 显式登记为 not-supported 并给出确定的 capability verdict。

## 关键证据

- 运行：esp32sim Tab5 会话，同一 session 3 次 panic，`MEPC 0x40058b82` / `MTVAL 0x0e02a03b` 三次一致；
  就绪等待 `application_readiness` 超时，`observation` 为 `NOT RUN`。
- 镜像：app0 segment 3 加载于 `0x40000020`、长度 1,675,088，覆盖 `0x40000020–0x40198F70`；
  `0x40058b82` 处 4 字节即 `0x0e02a03b`（与 MTVAL 相同），前后为 `blez`/`c.addi sp`/`c.sw`/`c.mv a3,sp`
  与 4 条相同 `0x8201223b` 组成的拷贝循环。
- 模型：`Cpu::new_esp32p4()` 仅 `ISA_HWLP`；`docs/esp32p4.md` "Xesppie decodes as illegal"；
  `docs/roadmap.md` 第 12 条把 Xesppie 列为未实现。
- 对照：同一覆盖链路里存在能启动到首帧/REPL 的 Tab5 镜像，因此不是 Tab5 整体不可启动。

## 文件

- `report.md`：完整报告（现象、复现、分析、期望、边界）
- `run.json`：结构化记录
- `evidence/facts.json`：本次判定的关键字段与哈希
- `evidence/serial-summary.txt`：串口摘要（保留三段 panic 的 PC/MTVAL 与 boot 标记）

## 未覆盖项

- 物理 Tab5 复验 `NOT RUN`：本机无 Tab5 DUT，无法确认该指令序列在硅片上的行为。
- ELF 符号化 `NOT RUN`：审查任务 `elf_status=not_uploaded`，只有 `9e8836aacd` 前缀，无法给出函数名。
- 指令 mnemonic `NOT RUN`：镜像内可用工具链无法解码 `0x0e02a03b`，只能确定 opcode 空间与代码路径。
- JIT 对照 `NOT RUN`：未在部署运行时上执行 `--no-jit`，无法完全区分解码器缺口与 JIT 误译。
- QOM / device_state、首帧、网络与触摸：Tab5 不暴露 QOM/device_state，本次未产生首帧。
