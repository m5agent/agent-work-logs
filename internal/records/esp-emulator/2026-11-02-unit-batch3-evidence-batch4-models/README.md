# Unit batch3 证据（12/12 PASS）、4 个模型 bug 修复、batch4 研究与 A+B 模型

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#108（batch4 研究）、#109（batch4 A+B）、#110（batch3 证据）（均已合入）
- 结果等级：virtual-device PASS（batch3 12 款）；hardware NOT RUN

## 结论

1. **batch3 12 款证据 12/12 PASS**（两棵并行树：A+B 用 0130+0133+0135，C 用 0131+0132；各自二进制 SHA 记录在 evidence）。
2. **证据发现 4 个真实模型 bug**（3 补丁）：
   - 0132：PbHub RGB 颜色写晚 1 字节；Ultrasonic 在 pad observer 内 set_input 触发 QEMU abort；SCD40 序列号少 1 字；
   - 0133：VMeter 默认 gain 与驱动分辨率表不一致（必需，非纯默认值）；
   - 0135：PCA9554 config 掩码反向；Scales RGB 只收首字节。
3. **batch4 研究 12 款**（#108）与 **A+B 6 款模型**（#109，0134：rs485-iso/laser-tx/co2l/neco/midi/tof4m）。
4. Unit 76 款：70 implemented + 6 planned（batch4 A+B）。
5. 并行补丁层 0130/0131/0132/0133/0135 的 canonical 顺序 reconciliation 待独立任务。

## 证据

- `docs/evidence/2026-11-02-unit-batch3/{README,summary}`、`patches/0132/0133/0135`
- `docs/unit-research/2026-11-02-batch4-protocols.md`、`patches/0134-unit-batch4ab.patch`
- 全量测试 1779 OK；四 check 全绿；3 个 PR CI 全绿后合入。

## 未覆盖

- 12 款各自物理/光学/声学/电气语义 NOT RUN（见 evidence 页）。
- batch4 6 款无 guest 证据（planned）；batch4 C 6 款未实现。
