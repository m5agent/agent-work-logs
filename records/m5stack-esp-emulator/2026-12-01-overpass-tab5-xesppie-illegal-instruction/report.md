# Overpass Satellite Tracker 1.0.0（Tab5）模拟器启动失败归因

## 任务背景

固件审查任务 `job-1b784c0bb1ad` 以 `manual_review` / `SIM_PARTIAL` / `E_SIM_MODEL_GAP` 收场，
结论是「tab5 虚拟后端仅部分覆盖，本次记录到异常终止（Illegal instruction）。现有证据无法区分
固件问题与模拟器模型缺口」。本次工作的目标是把这条失败归因到具体层（模型/外设缺失、QEMU 断言、
启动竞态、镜像或分区解析、固件自身崩溃），并且只在能归因到模拟器时提交可复现的 issue。

## 环境与输入

| 项 | 值 |
| --- | --- |
| 设备 | Tab5（ESP32-P4NRW32，1280×720，16 MiB flash / 32 MiB PSRAM） |
| 固件 | Overpass Satellite Tracker 1.0.0，`overpass-tab5-1.0.0.bin`，16,690,368 B |
| 固件 SHA-256 | `22796cb81f121d286b2ec2c73134770d72c4379e32b08d24a71f7ae0491c8dfe` |
| 组合镜像 SHA-256 | `dc91b45f9ad778ab71f3483c130b77f44fc10e75eac1db7804ceacec710f0ccf`（16 MiB） |
| 运行时 | esp32sim，board `m5stack-tab5`，commit `3d84a44a`，binary `21f24fac…`，ROM `esp32p4_rev0_rom.elf`（`948f2c7d…`） |
| 审查任务 | `job-1b784c0bb1ad`（lane `SIM_PARTIAL`） |
| 证据 | 串口 28,292 B（SHA-256 `09ec2970…`）、`crash-diagnostics.json`、`emulator-failure.json`、`analysis.json`、`session.json` |

app descriptor：project `arduino-lib-builder`，IDF `v5.5.6-436-ga45de8ccca1`，ELF 前缀 `9e8836aacd`；
分区表含 `app0`（`0x10000`，4,980,736 B）、`coredump`、`storage`（SPIFFS，未格式化）与 `earth`
（`0x5E0000`，10,616,832 B）。`elf_status=not_uploaded`，无法符号化。

## 现象

每次上电/复位后约 1.1 s 出现同一段串口：

```text
[boot] Overpass v1.0.0
[boot] started by power-on
E (1071) lcd.dsi: esp_lcd_dpi_panel_register_event_callbacks(637): on_vsync callback not in IRAM
[screen] page flipping unavailable (one framebuffer)
[earth] texture mapped: 10529984 bytes at 0x40310000
Guru Meditation Error: Core  1 panic'ed (Illegal instruction). Exception was unhandled.
MEPC    : 0x40058b82  RA : 0x40052324  SP : 0x4ff54430
MCAUSE  : 0x00000002  MTVAL : 0x0e02a03b  MHARTID : 0x00000001
```

同一会话内 panic 3 次（`panic_count=3`，`repeated_resets=true`），3 次 `MEPC`/`MTVAL` 完全一致；
每次之后 `Rebooting...`，下一轮 `[boot] started by a crash`。就绪等待超时（HTTP 408
`application_readiness`），`observation` 采样 0 s、`interactions` 未执行、无首帧。

## 判定过程

1. **排除镜像/分区解析**：bootloader（`0x2000`）、分区表（`0x8000`）、app0（`0x10000`）均通过校验，
   app descriptor 与 ELF 哈希前缀一致；虚拟烧录 `verified=true`，会话进入 `running`。
2. **排除启动竞态**：3 次 panic 固定在同一 PC 与同一 MTVAL，重启不改变位置。
3. **定位故障指令**：`0x40058b82` 落在 app0 segment 3（load `0x40000020`，len 1,675,088，
   覆盖 `0x40000020–0x40198F70`）内，即 flash 映射的 text 段；该地址的 4 字节正是 `0x0e02a03b`，
   与 `MTVAL` 一致，说明模拟器按 illegal instruction 上报的是这条指令本身，而不是取指错位或栈破坏。
4. **按段首对齐反汇编**：该处是一个按块拷贝/填充的例程（`blez` → 保存 `a2`、`a3 = sp` →
   自定义指令 → 恢复栈 → 以 `a1` 字节数拆成 4 字节循环，循环体是 4 条相同的 `0x8201223b`，
   尾部再处理余数字节）。这不是随机跳入数据段，而是 SIMD 加速的拷贝/填充代码路径。
5. **确认 opcode 空间**：`0x0e02a03b` 与 `0x8201223b` 的 opcode 为 `0x3b`（RV32IMAFC 下保留），
   同一段前后还密集出现 opcode `0x5f` 的自定义字；这些都属于 P4 的 Xesppie（SIMD）空间。
6. **对照模型**：esp32sim 的 `Cpu::new_esp32p4()` 只设 `isa_ext = ISA_HWLP`（Xesploop），
   `docs/esp32p4.md` 明确 "Xesppie decodes as illegal"，`docs/roadmap.md` 第 12 条把 Xesppie
   列为未实现；这正好解释 `MCAUSE=2` 的 illegal instruction。
7. **对照设备**：同一 runtime 上存在能启动到首帧/REPL 的 Tab5 镜像，说明不是 Tab5 整体不可启动。

## 结论

本次失败归因为 **esp32sim P4 模型缺少 Xesppie（SIMD）指令支持**：固件在 `[earth]` 分区 mmap 之后
进入 SIMD 拷贝路径，模拟器在该指令上抛出 illegal instruction，IDF panic handler 打印后按
`SW_CPU_RESET` 重启循环。已提交
[m5agent/m5stack-esp-emulator#345](https://github.com/m5agent/m5stack-esp-emulator/issues/345)，
正文包含固件名/版本/SHA、job id、复现配方、证据摘要、期望行为与证据等级。

## 未覆盖项与风险

- 物理 Tab5 复验 `NOT RUN`：本机无 Tab5 DUT；不能 100% 排除固件在这几个字节上的问题。
- ELF 符号化 `NOT RUN`：无 ELF，只有 `9e8836aacd` 前缀，无法给出函数名与源码行。
- 精确 mnemonic `NOT RUN`：镜像内工具链无法解码 `0x0e02a03b`，只能确定 opcode 空间与代码路径。
- `--no-jit` 对照 `NOT RUN`：未在部署运行时上执行，无法完全区分解码器缺口与 JIT 误译。
- QOM / device_state `NOT RUN`：Tab5 的 `features.qom=false`、`device_state=false`。
- 首帧、网络与触摸 `NOT RUN`：本次未到达就绪，也未执行交互。

## 回滚

本记录只新增文档与 issue，无代码改动，无需回滚。
