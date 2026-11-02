# Unit batch5 证据、patch-chain reconciliation 2、batch7 研究

- 日期：`2026-11-03`（跨 11-02 深夜）
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#121（batch5 12 款证据 0141）、#122（reconciliation 2：0140/0141 → 22 层链）、#123（batch7 研究）（均已合入）
- 结果等级：virtual-device PASS（batch5 12 款）；hardware NOT RUN

## 结论

1. **batch5 12 款证据 12/12 PASS**（#121）：pbhub-v11/op90/rgb-led-10cm/8angle/kmeter-iso-v11 + pahub-v20/rtc/tmos-pir/neohex/lora-e220-433/zigbee/nbiot2；证据发现并修复 **4 个真实模型 bug**（0141：op90 无可写 digital-level、RTC 停止时钟被覆盖、TMOS fixture/位定义/page、KMeter fixture 同步）。
2. **patch-chain reconciliation 2**（#122）：0140/0141 纳入 canonical 链（22 层：…→0139→0140→0141），并修复官方补丁格式缺陷（0140 重复 stat、0141 缺 diff 头）；22/22 apply、树一致。
3. **batch7 研究 12 款**（#123）：env-ii/mini-bps-v11/mini-imu-pro/hbridge-v11/cardkb-original/mini-tof-90/hex/mini-pdm/catm/catm-gnss/lorawan-cn470/can，含地址/驱动错配/无驱动等 unresolved。
4. Unit 100 款：94 implemented + 6 planned（batch6 首批）。

## 证据

- `docs/evidence/2026-11-02-unit-batch5/`
- `patches/0141-unit-batch5-evidence-fixes.patch`（新 sha256 `42bf76f8…`）
- 全量测试 1814 OK；四 check 全绿；3 个 PR CI 全绿后合入。

## 未覆盖

batch5/batch6 物理/热/RF/蜂窝/多总线/音频/光学语义 NOT RUN；PORT.B/C 用 cores3 PORT.A harness；地址冲突（0x26/0x68/0x77/0x5A/0x51/0x70/0x62/0x29）登记；batch7 12 款未实现。
