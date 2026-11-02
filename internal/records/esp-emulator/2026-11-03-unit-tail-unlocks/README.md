# Unit 尾部解锁：unit-id / CAN / LoRaWAN / glass / batch12 模型层

- 日期：`2026-11-03`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#149（unit-id 0156）、#150（batch11 driver-gap 研究）、#151（batch11 6 款证据）、#152（CAN/LoRaWAN 0157? 实际无补丁）、#153（batch12a 0158）、#154（glass 0157）、#155（batch12b 0159）、#156（recon11 → 39 层）（均已合入）
- 结果等级：virtual-device PASS（限定路径）；hardware NOT RUN

## 结论

1. **unit-id 解锁**（#149，0156）：ATECC608A wake-to-address-0 + 命令帧保留 + 精确 CRC + 响应模式；guest 证据 PASS（revision 0x260/serial/SHA/GEN_KEY 固定非敏感向量）；已实现 129→130。
2. **CAN/LoRaWAN lane 解锁**（#152）：真实根因是 Unit runtime 契约错误（属性名与 QOM 不符）与 ASR650x UART bootstrap 时序，非 QEMU 缺控制器；can/mini-can 用真实 TWAI+m5-canbus 帧观测/注入，lorawan-us915 AT 字节层；130→133。
3. **batch11 证据**（#151）：6 PASS（lorawan-as923/eu868、rf433t/r、audioplayer、fingerprint2），glass BLOCKED（后由 #154 解锁）；133→136。
4. **glass 解锁**（#154，0157）：根因是 M5GFX M5UnitGLASS 自定义 REG_INDEX 协议（非 SSD1309），修复后 guest commands=4366/data=13144/pages=44；136→137? （实际链到 139/140 由并行合并决定）。
5. **batch11 协议研究**（#150）：17/17 driver-gap Unit 均有公开协议（上游 UIFlow2 master f20d5a0 + 官方协议 PDF/datasheet），纠正此前“无公开协议”结论。
6. **batch12a/b 模型层**（#153/0158、#155/0159）：17 款 driver-gap Unit 获得寄存器级 QEMU 模型（byteswitch/bytebutton/step16/timerpwr/mq/8servos2-i2c/cardkb2；bmm350/ina226×2/roller×4/8servos2-chain/chainbus/cat1-cn），全部 planned、无 guest 证据。
7. **recon11**（#156）：0157/0158/0159 三向冲突解决，canonical **39 层**完整可复现（39/39 apply、树一致）。
8. Unit 160 = **140 implemented + 20 planned**（20 = 2 DEFER + 18 已建模待 guest 证据）。

## 证据

- `docs/evidence/2026-11-03-unit-id-unblock/`、`unit-batch11/`、`glass-unblock/`
- `docs/unit-research/2026-11-03-batch11-driver-gap-protocols.md`
- patches 0156/0157/0158/0159；全量测试 1917 OK；四 check 全绿；CI 全绿后合入。

## 未覆盖

物理语义全部 NOT RUN；20 planned 中 18 款已建模但无 guest 字节层证据（下一阶段 raw I2C/UART 探针取证），mini-bps-v11/mini-pdm 保持 DEFER。
