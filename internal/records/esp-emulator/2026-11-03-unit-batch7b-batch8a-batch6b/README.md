# Unit batch7 剩余 7 款、batch8 首批 5 款、batch6b 证据

- 日期：`2026-11-03`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#129（batch7 剩余 7 款 0145）、#130（batch8 首批 5 款 0146）、#131（batch6b 证据 0147）（均已合入）
- 结果等级：virtual-device PASS（batch6b 5 款）；hardware NOT RUN

## 结论

1. **batch7 剩余 7 款**（0145）：hex（37-LED RMT 复用）、mini-pdm **DEFER**（无 Unit PDM 驱动）、catm/catm-gnss/lorawan-cn470（UART fixture responder）、can（真实 CanBusClient + QOM inject-hex）、mini-imu-pro（BMI270 init burst + BMP280 + 简化 BMM150 aux）。
2. **batch8 首批 5 款**（0146）：pahub-v21（mask-only + dip-address）、gps-v11/gps-sma（NMEA 注入 + baud fixture）、lcd（新增 CONTROL_UNIT_LCD ST7789V2 命令表 + framebuffer）、mini-can **DEFER**（CAN attachment 未建模）。
3. **batch6b 证据 5 PASS + unit-id BLOCKED**（0147）：thermal2/qrcode/uwb/dmx/finger 各可见会话；证据修复 **3 个真实模型 bug**（UART responder arming、Finger GET_VERSION 两帧、Thermal2 fixture 槽位）；unit-id 因 ATECC 驱动 wake 写地址 0x00（绑定 0x35 从机无法接收）保持 planned。
4. Unit 123 款：105 implemented + 18 planned。
5. 0145/0146/0147 为并行补丁层，需 reconciliation 4 纳入 canonical 链（已排期）。

## 证据

- `docs/evidence/2026-11-03-unit-batch6b/`
- `patches/0145-unit-batch7b.patch`、`0146-unit-batch8a.patch`、`0147-unit-batch6b-evidence-fixes.patch`
- 全量测试 1850 OK；四 check 全绿；3 个 PR CI 全绿后合入。

## 未覆盖

batch7/8 新模型无 guest 证据（planned）；RF/蜂窝/显示光学/声学/CAN 电气 NOT RUN；unit-id blocked（wake-to-address-0 需模型支持）。
