# Unit batch10 登记（160 收口）、batch8 12 款证据

- 日期：`2026-11-03`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#142（batch10 a/b 18 款登记 0152）、#143（recon8 →33 层）、#144（batch8 12 款证据 0153）（均已合入）
- 结果等级：virtual-device PASS（batch8 10 款）；hardware NOT RUN

## 结论

1. **batch10 a/b 18 款登记**（#142，0152）：catalog 142→**160**（159 产品 + servo8-hat）；184/184 unit 全部有登记或边界结论（c 类 25 款边界）。a 类 6 建模型（dcssr/puzzle/dof6/dof9/dof10/asr）、ina226-1a 仅登记；b 类 11 款仅 planned 契约。
2. **reconciliation 8**（#143）：0152 直接干净 apply 入 33 层 canonical 链。
3. **batch8 12 款证据**（#144，0153）：**10 PASS + 2 BLOCKED**（mini-can CAN attachment gap、lorawan-us915 驱动/产品错配且 AT 未到 Unit lane）；发现并修复 **Unit LCD read-after-command bug**（0146 模型写 FINISH 清空命令缓冲 → 冻结驱动 READ_ID 读阶段空）。
4. Unit 160 款：**123 implemented + 37 planned**。
5. 0153 base = 32 层链，33 层链尾需 reconciliation 9 纳为 34 层（已排期）。

## 证据

- `docs/evidence/2026-11-03-unit-batch8/`
- `patches/0152-unit-batch10ab.patch`、`0153-unit-batch8-evidence-lcd-read.patch`
- 全量测试 1885 OK；四 check 全绿；3 个 PR CI 全绿后合入。

## 未覆盖

显示光学/透明区、GNSS RF、蜂窝 RF、LoRa RF、LoRaWAN Join、CAN 电气、声学 NOT RUN；2 款 BLOCKED 保持 planned。
