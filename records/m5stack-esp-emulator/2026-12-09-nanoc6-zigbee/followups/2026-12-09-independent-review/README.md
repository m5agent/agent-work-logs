# NanoC6 原版 Zigbee 离网重入独立复核

- 日期 `2026-12-09`
- 结果 `PASS`（virtual-device validation）
- 工作类型 `pr_review`
- 来源 [esp32sim #49](https://github.com/m5agent/esp32sim/pull/49) · [平台 #442](https://github.com/m5agent/m5stack-esp-emulator/pull/442)
- Runtime merge `99908ab011ba83f4f18d78b95440dd5b31397437`
- 平台 merge `739d85c02f89dbee3ccd302e69eeb4e394b45709`

原版 NanoC6 light 在独立 Device Service 双租约完成入网、On/Off/On、ZDO 离网、重入及 Off。直连对照核实 eFuse 派生地址、来宾 MAC 寄存器、关联帧与两次 ZDO 响应相同，断路负控仅扫描。两次服务运行均先保存 ZIP，再停止双租约并释放 Flash。

- [复核报告](report.md)
- [执行记录](run.json)
- [脱敏证据](evidence/independent-summary.json)

Wi-Fi/BLE 共存、物理硬件与 RF、浏览器 WASM 来宾均为 `NOT RUN`。
