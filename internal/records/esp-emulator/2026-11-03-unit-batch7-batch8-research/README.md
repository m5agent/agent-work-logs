# Unit batch7 首批模型、patch-chain reconciliation 3、batch8 研究

- 日期：`2026-11-03`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#127（recon3：0142/0143/0144 → 25 层链）、#128（batch8 研究）（已合入）
- 结果等级：planned 模型；无新 guest 证据

## 结论

1. **reconciliation 3**（#127）：0142/0143/0144 纳入单一 canonical 链（25 层：…→0141→0142→0143→0144），pristine 25/25 apply、树一致；README canonical 到 0144，next free 0145。
2. **batch8 研究 12 款**（#128）：pahub-v21/lcd/oled/mini-oled/glass2（I2C）、gps-v11/gps-sma/nbiot-cn/lora-e220-920/lorawan-us915（UART）、mini-can/mic（CAN/ADC）；显示地址三方冲突、GPS 波特率、LoRaWAN 驱动错配、MIC 无驱动等 unresolved。
3. Unit 111 款：100 implemented + 11 planned。
4. 下一步：batch6b 证据、batch7 剩余 7 款实现（0145）、batch8 首批 5 款实现（0146）。

## 证据

- `docs/unit-research/2026-11-03-batch8-protocols.md`
- `patches/0142/0143/0144`（新 sha256 已录 README）
- 全量测试 1832 OK；四 check 全绿；2 个 PR CI 全绿后合入。

## 未覆盖

batch6b/7/8 均无 guest 证据（planned）；batch8 显示/摄像头/LoRaWAN/CAN 等语义 NOT RUN。
