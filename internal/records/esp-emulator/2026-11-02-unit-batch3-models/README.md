# Unit batch3 12 款数据面与 batch3 研究

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#104（研究）、#106（A+B 8 款）、#107（C 4 款）（均已合入）
- 结果等级：transaction model 完成；guest 证据待 batch3 证据任务

## 结论

1. **batch3 A+B 8 款**（0130）：rfid（复用 CONTROL_RFID2 0x28）、tube-pressure（GPIO ADC）、laser-rx（GPIO 数字输入）、extio（CONTROL_PCA9554 0x27）、dac2（CONTROL_DAC2 0x59）、scales（CONTROL_SCALES 0x26）、vmeter（US_ADS1115_VMETER + EEPROM 0x49/0x53）、adc（US_ADS1100 0x48）。
2. **batch3 C 4 款**（0131）：env-iv（US_SHT4X 0x44 + BMP280 0x76 双从机）、co2（US_SCD40 0x62 命令+CRC）、pbhub（CONTROL_PBHUB 单 0x61 命令空间，**修正研究草稿的 7 地址说法**）、ultrasonic-io（GPIO trigger/echo 时序）。
3. 12 款 catalog/profiles 均 planned、带 blocker/地址冲突/unresolved；离线 QOM smoke 全部 PASS（不代表功能验证）。
4. **batch3 研究 12 款**协议与 catalog 草稿（#104），含 5 处驱动快照 vs master 语义差异。

## 证据

- `patches/qemu-m5stack-peripherals/0130-unit-batch3ab.patch`、`0131-unit-batch3c.patch`
- `docs/unit-research/2026-11-02-batch3-protocols.md`
- 全量测试 1766/1771 OK（skipped=10）；四 check 全绿；3 个 PR CI 全绿后合入。

## 未覆盖

12 款均无 guest 证据（planned）；物理/光学/声学/电气语义 NOT RUN；地址冲突（0x26/0x48/0x59/0x76/0x44/0x53/0x28/0x50?）已登记。
