# M5StickT2 热成像主机、Unit batch2/batch2b 数据面与证据、batch3 研究

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：#100–#105（均已合入）
- 结果等级：virtual-device PASS（限定路径）；hardware NOT RUN

## 结论

1. **M5StickT2 (K016-T2)**（0124，最后一个 ESP 视觉主机）：FLIR Lepton 3.0 CCI + VoSPI 模型；bare-metal 探针经真实 HSPI 读 3 帧（FNV-1a digest 与宿主 oracle 一致、0 包错误），ST7789 135×240 渲染 32,400 非黑像素；官方 demo 仅证明同板固件可启动（热成像/UI NOT RUN）。设备 32→33。
2. **Unit batch2 前 6 款**（0125）：joystick/watering/fader/dac/bps/adc-v11 数据面；证据 6/6 PASS（发现并修复 0125 MCP4725 fast-mode 3 字节写 bug → 0127），profile 升 implemented。
3. **Unit batch2b 6 款**（0126）：env/ameter/extencoder/ain4-20ma/acssr/gesture；证据 6/6 PASS（发现并修复 0126 AMeter EEPROM 跨距 0128、写偏移 off-by-one 0129），profile 升 implemented；**ACSSR 市电安全 blocker 写死，仅 I2C 事务观测**。
4. **Unit research batch3 12 款**（#104）：rfid/vmeter/scales/dac2/extio/adc/env-iv/co2/pbhub/tube-pressure/laser-rx/ultrasonic-io 协议与 catalog 草稿；标注 5 处驱动快照 vs master 语义差异与地址冲突。
5. Unit 58/184 全部 implemented（含 A/B/C + batch2/2b 共 24 款有 Device Service 证据）。

## 证据

- `docs/evidence/2026-11-02-stickt2-host/`、`docs/evidence/2026-11-02-unit-batch2/`、`docs/evidence/2026-11-02-unit-batch2b/`
- `docs/unit-research/2026-11-02-batch3-protocols.md`
- 平台测试 1759 OK；四 check 全绿；6 个 PR CI 全绿后合入。

## 未覆盖

- StickT2：物理 LWIR/镜头/热测量、Lepton 机械电气、PDM 麦克风、Grove、编码器实际接线、AXP192/PCF8563/MPU6886 板级数据面、完整工厂 UI、真机。
- Unit：各款物理/电气/光学/机械语义 NOT RUN（详见 evidence 页）；acssr 市电安全不可宣称。
