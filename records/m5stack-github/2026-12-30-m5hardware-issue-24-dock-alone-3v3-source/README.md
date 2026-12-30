# M5_Hardware #24 单底座供电 SCL/SDA 0 V 的轨道来源判别与下一步测量

- 日期：`2026-12-30`（CST；对应 issue 评论 `2026-12-30T00:17:56Z`）
- 结果：`REVIEW`（code-level verification：Voice Pyramid 原理图第 1–2 页；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 原理图版本：Voice Pyramid（2025-07-28）`sche_ECHOPyramid_page_01/02.png`；`zh_CN/schematic/Voice Pyramid.md`
- 环境：macOS 主机；只读公开原理图；本地 Device Service 设备列表只读查询

## 结论

本轮只回答作者 2026-12-30T00:17:56Z 的底座单测测量与测点确认问题：

1. **测点本身选对了网络，但“底座单独供电（Atom 未入座）”这一实验设置测不出 `MAIN_3V3` 死轨。** Voice Pyramid 原理图上 `MAIN_3V3` 不是底座 LDO 产生的，而是 AtomS3R 自身 `3V3` 引脚（U8 pin 9，经 J4 pin 3）提供的；底座主机侧 `J5` pin 3 为 `SYS_3V3`，给 STM32 与 Si5351 供电，R22/R23 也上拉到 `MAIN_3V3`。Atom 未入座时该轨没有电源，R22/R23 没有上拉电源，SCL/SDA 读 ~0 V、R22/R23 上端与 `J3 ISP` pin 1 读 0 V 都是**预期值**，不能推出底座稳压器损坏或芯片锁死。
2. **底座本地的 3.3 V 源只有 U9 `TPS7A2033PDBVR`**，由 `USB_5V` 经 L2 产生 `AUDIO_VDD`；底座单独供电时唯一应存在的 3.3 V 轨是 `AUDIO_VDD`。作者已测 `USB_5V = 5.03 V` 说明 U6 `AW32901FCR` 通路正常。
3. **作者已有读数的解释**：`SDA–SCL = 9.4 kΩ` 正好是 R22+R23（2×4.7 kΩ）经浮空的 `MAIN_3V3` 串联，说明两颗上拉到 `MAIN_3V3` 都完整且两线之间无低阻短路；`SCL→GND = 27.5 kΩ`、防静电二极管 0.53–0.54 V 与“上拉网络完整 + 3.3 V 轨无源”一致。未入座时 STM32/Si5351 也因 `SYS_3V3 = 0 V` 而失电，其 I2C 引脚经 ESD 二极管钳位，同样会让两线接近 0 V；因此“死轨”与“芯片拉低”两种假设在这个设置下给出相同读数，不能区分。
4. **下一步测量（底座侧）：**
   - **入座后**（Atom 坐在底座上、底座供电，保持复现全 NAK 的供电配置）：量 R22/R23 上端（`MAIN_3V3`）、`J3 ISP` pin 1（`SYS_3V3`）、SCL/SDA 空闲电平、`J3 ISP` pin 4（STM32 `NRST`）。预期 `MAIN_3V3 ≈ SYS_3V3 ≈ 3.3 V ±5%`、`NRST ≈ 3.3 V`。若 Atom 自身 3V3（U8/U2 输出）有 3.3 V 但底座侧 `SYS_3V3` 为 0 V → J4/J5 pin 3 接触/焊点开路；若 `SYS_3V3 = 3.3 V` 而 SCL/SDA 仍 ~0 V → 有器件在拉低/钳位总线，先看 `NRST` 排除 STM32 复位，再在底座侧用示波器定位。
   - **底座单独（Atom 未入座）**：量 `AUDIO_VDD`（U9 OUT / ES8311、ES7210 VDD），预期 3.3 V；若 0 V 才是真的底座本地电源故障（U9/L2/USB_5V）。`MAIN_3V3`、`SYS_3V3`、`J3 pin 1`、`NRST` 在未入座时预期就是 0 V，无需在这几个点测。
   - **作者问的断电对地电阻**：值得测，且在 Atom 未入座下测 `MAIN_3V3/SYS_3V3`、`AUDIO_VDD`、SCL/SDA 对 GND。预期不应出现接近 0 Ω（如 <10 Ω）的低阻短路；未上电时 `SYS_3V3`/`SYS_3V3` 网络上的 STM32/Si5351 ESD 与漏电会给出 kΩ 级以上读数，属正常。另测 `J5` pin 3（底座侧）到 R22/R23 上端通断（几 Ω），可在不依赖 Atom 的情况下直接检查 J5 3.3 V 通路。
   - 与 M5Stack 支持沟通时：单底座 0 V 本身不能作为证据；应以入座后 `SYS_3V3` 实测和 J5 pin 3 通断结果判定是 J5/触点类故障（保修/维修）还是底座侧总线被拉低/短路。

## 关键证据

- 原理图第 2 页（2025-07-28）：U8 AtomS3R pin 9 `3V3 -> MAIN_3V3`；J4 pin 3 `MAIN_3V3`；R22/R23 各 4.7 kΩ 上拉到 `MAIN_3V3`（分别接 `G39`/`G38`）；J5 pin 3 `SYS_3V3` 接 STM32 `VDD/VDDA`、`J3 ISP` pin 1 与 Si5351 `VDD`；`USB_IN -> U6 AW32901FCR -> USB_5V`；`USB_5V -> U7 CH213K -> SYS_5V`（J5 pin 1/2）；`USB_5V -> L2 -> U9 TPS7A2033PDBVR -> AUDIO_VDD`。
- AtomS3R 原理图（C126）：U2 `JW5712` 由 `VIN_5V` 产生 `VDD_3V3`；AtomS3R 自身不含 J4/R22/R23，验证 `MAIN_3V3` 来自 Atom 3V3 引脚。
- 本地 Device Service 只读查询（2026-12-30）：45 个 profile，含 `atoms3r`（esp32sim simulated/display）；无 Voice Pyramid 底座、五颗 I2C 从机或电源轨模型。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/dock-only-measurement-evidence.md`：原理图与作者读数逐项核对
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid 实物，无法测量电源轨/通断/波形）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 未建模 Voice Pyramid 底座、五颗 I2C 从机与电源轨；且本轮为电气测量问题，模型不可替代）。
- 入座全 NAK 根因仍未定位；需作者回传入座测量结果与 J5 pin 3 通断。
- 公开原理图资源缺第 3 页，但本轮用到的供电/I2C/连接器页（第 1–2 页）齐全。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8204631724>
  （1 条，英文，只回答本轮底座单测读数、测点确认与断电对地电阻问题；issue 仍 OPEN，未 close、未 push 外部仓库、未改他人仓库）
