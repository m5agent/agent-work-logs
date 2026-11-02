# Patch-chain reconciliation、batch4 12 款证据、batch5 首批模型

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#113（batch5 首批 5 款）、#114（patch-chain reconciliation）、#115（batch4 12 款证据）（均已合入）
- 结果等级：virtual-device PASS（batch4 12 款）；hardware NOT RUN

## 结论

1. **Patch-chain reconciliation**（#114）：把并行 QEMU 补丁层重导出为单一 canonical 链
   `75f1d24 → 0120…0129 → 0131 → 0134 → 0136 → 0130 → 0133 → 0135 → 0132 → 0137`；
   pristine canonical 上 18/18 apply 通过，最终树与 3-way 合并树 diff 为空；重导出 0130/0132/0133/0135/0137 五个补丁（编号不变）。
2. **batch5 首批 5 款**（#113，0137）：pbhub-v11/op90/rgb-led-10cm/8angle/kmeter-iso-v11 数据面；QOM smoke 19/19。
3. **batch4 12 款证据**（#115，0138）：12/12 PASS；证据发现并修复 ACMeasure 视图/ASCII 偏移、Weight HX711 pad 重入 abort 两个真实 bug；profile 12 条→implemented。
4. Unit 87 款：82 implemented + 5 planned。

## 证据

- `patches/0138-unit-batch4-evidence-fixes.patch`、`0137-unit-batch5a.patch`
- `docs/evidence/2026-11-02-unit-batch4/`
- 全量测试 1797 OK；四 check 全绿；3 个 PR CI 全绿后合入。

## 未覆盖

batch4 端口 caveat（PORT.B/C 未准入，cores3 PORT.A harness）、AC 市电/隔离、UHF RF、激光光学、HX711 电气、电机物理、传感器精度、DDS burst/快照、gps checksum、midi 波特率、neco 35/70 等 NOT RUN/unresolved。
