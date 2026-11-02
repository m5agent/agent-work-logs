# Unit B 类 4 款事务模型与 Atom Echo (C008-C) 主机接入

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：[#90](https://github.com/m5agent/m5stack-esp-emulator/pull/90)、[#91](https://github.com/m5agent/m5stack-esp-emulator/pull/91)（均已合入）
- 结果等级：virtual-device PASS（Atom Echo）；Unit B 类仅 transaction model（无 guest 证据）

## 结论

1. **Unit B 类 4 款**（0119）：`dlight`(BH1750 0x23)、`accel`(ADXL345 0x53)、`4relay`(0x26)、`weight-i2c`(0x26) 的 QEMU I2C transaction model + planned 契约。cat 39→43；未升级 runtime（无 guest 证据）。4relay 位序按官方驱动（RELAY1=bit0/LED1=bit4），产品页冲突、0x26 地址冲突、0x60/DEVID unresolved 均显式登记。
2. **Atom Echo / Atom Voice (C008-C)**（0117）：官方硬件纠正——**没有 ES8311**，实际是 NS4168 无寄存器 I2S 功放（I2S1: G19/G33/G22）+ SPM1423 PDM 麦克风（I2S0: G33/G23）。新 machine `m5atomecho`；官方 UIFlow2 v2.5.4 精确镜像（GitHub release SHA `8bae8739…`）矩阵 3/3 PASS；NS4168 PCM 47,920 非零/34,567 p2p，SPM1423 经真实 I2S0 PDM RX DMA 消费确定性 fixture。设备 29→30。

## 证据

- `docs/evidence/2026-11-02-atom-echo-host/`、`patches/0117-atomecho-board.patch`
- `patches/0119-unit-i2c-batch2.patch`、`platform/tests/test_unit_i2c_batch2_patch.py`
- 全量平台测试 1734 / 1741 OK（skipped=10）；四 check 全绿；两 PR CI 全绿后合入。

## 未覆盖

- Unit：4 款均无 guest 证据（planned）；4relay 触点/负载/时序、weight 0x60/校准、accel 物理量程、dlight 光学 NOT RUN。
- Atom Echo：NS4168/PA 模拟增益与声学、真实麦克风灵敏度/SNR、共用 G33 同时录放、IR G12、Grove Unit、USB、网络、第三方固件、浏览器准入、真机。
