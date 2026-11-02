# M5Stick、AtomS3R-M12、Unit C 类证据、剩余主机边界决策

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：[#93](https://github.com/m5agent/m5stack-esp-emulator/pull/93)、[#94](https://github.com/m5agent/m5stack-esp-emulator/pull/94)、[#95](https://github.com/m5agent/m5stack-esp-emulator/pull/95)、[#96](https://github.com/m5agent/m5stack-esp-emulator/pull/96)、[#97](https://github.com/m5agent/m5stack-esp-emulator/pull/97)、[#98](https://github.com/m5agent/m5stack-esp-emulator/pull/98)、[#99](https://github.com/m5agent/m5stack-esp-emulator/pull/99)（均已合入）
- 结果等级：virtual-device PASS（限定路径）；hardware NOT RUN

## 结论

1. **M5Stick (K016)**（0121）：SH1107 OLED + MPU9250 模型；EasyLoader FactoryTest 提取修正（少拷 0x10000 字节）；确定性 icount 启动到原生 `mpu9250 addr: FF`，SH1107 init+4096B GDDRAM；工厂固件 legacy I2C FIFO 路径未闭环 → blocked（不造数据）。矩阵 firmware lane PASS 2/2。
2. **AtomS3R-M12**（0122）：OV3660 模型 + 共享官方 UIFlow2 CAM 镜像（条目标述覆盖 M12）；`M12_PID 3660`、QVGA/VGA/HD 帧 + 5 帧流，宿主 oracle 一致；社区 UVC demo 黑盒识别 OV3660 但 MJPEG 未建模（NO-SOI）。
3. **Unit C 类 3 款**（0123）+ guest 证据：ncir2/extio2/hbridge 各 1 个 Device Service 会话 PASS；profile→implemented、catalog 保持 partial；ncir2 380°C 编码上限饱和显式登记。
4. **B 类证据**（#93）：dlight/accel/4relay/weight-i2c 4/4 PASS；同时修复已合入 0119 的 BH1750 命令掩码 bug（0120）。
5. **剩余 5 款主机边界**：Ext=boundary-only、AtomS3R AI Chatbot/CAM AI Chatbot/M12 Volcengine Kit=composition-only（不新增 alias）、StickV=boundary-only（K210）。实际检索 M5Burner/GitHub release/boards/UIFlow2 board map。
6. **Unit 研究第二批 12 款**：joystick/dac/watering/fader/bps/env/adc-v11/extencoder/ain4-20ma/acssr/ameter/gesture 协议与 catalog 草稿（planned）。

## 证据

- `docs/evidence/2026-11-02-m5stick-host/`、`docs/evidence/2026-11-02-atoms3r-m12-host/`、`docs/evidence/2026-11-02-unit-bclass/`、`docs/evidence/2026-11-02-unit-cclass/`
- `docs/plans/2026-11-02-host-boundary-decisions.md`、`docs/unit-research/2026-11-02-batch2-protocols.md`
- 平台测试 1747 OK；四 check 全绿；7 个 PR CI 全绿后合入。

## 未覆盖

- M5Stick：工厂固件 legacy I2C FIFO/按键/九轴/UI、AK8963/DMP、SH1107 光学、buzzer/IR/LED、Grove、USB、真机。
- M12：物理光学、DVP/SCCB 电气、UVC/MJPEG、流中改 framesize。
- Unit：4relay 触点/负载、dlight 光学、accel 物理量程、weight 校准、ncir2 红外/报警状态机、extio2 ADC/舵机/RGB、hbridge 电机电气、真机。
- 组合件级验证未做；Ext/StickV 保持 visual-only。
