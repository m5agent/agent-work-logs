# Unit batch5 全部模型、batch6 首批 6 款、patch-chain 文档 follow-up

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#116（batch5 剩余 7 款 0139）、#117（patch-chain 文档）、#118（batch6 研究）、#119（batch6 首批 6 款 0140）、#120（0137→0138 引用清理）（均已合入）
- 结果等级：planned 模型；guest 证据待 batch5 证据任务（进行中）

## 结论

1. **batch5 12 款全部实现**：#113（首批 5 款 0137）+ #116（剩余 7 款 0139）。其中 pahub mask-only、RTC 虚拟时钟、UART AT/fixture responder 为三种新框架的最小语义。
2. **batch6 研究 12 款**（#118）+ **首批 6 款实现**（#119，0140）：mini-scales/rgb-led-strip-50cm/op180/synth/mini-imu/env-pro。
3. **patch-chain 文档**（#117）：canonical order 更新到 0139/20 层、next free 0140+；0138 补丁 body 改为链尾描述（新 sha256 dc205978…）。
4. **0137→0138 引用清理**（#120）：batch4 证据引用全部对齐 0138，batch5 状态文档修正；全仓 batch4 语境 0137 残留 = 0。
5. Unit 100 款：82 implemented + 18 planned（batch5 12 + batch6 6）。

## 证据

- `patches/0139-unit-batch5b.patch`、`0140-unit-batch6a.patch`
- `docs/unit-research/2026-11-02-batch5-protocols.md`、`batch6-protocols.md`
- 全量测试 1812 OK；四 check 全绿；5 个 PR CI 全绿后合入。

## 未覆盖

batch5/batch6 均无 guest 证据（planned）；RF/蜂窝/Mesh/多总线/热成像/称重/音频/光学语义 NOT RUN；PORT.B/C 准入 caveat 保留；batch6 剩余 6 款（unit-id/thermal2/qrcode/uwb/dmx/finger）待实现。
