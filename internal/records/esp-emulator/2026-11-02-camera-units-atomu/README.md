# 相机 SCCB 闭环、A 类 Unit guest 证据、AtomU 主机与固件来源策略

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：[#86](https://github.com/m5agent/m5stack-esp-emulator/pull/86)、[#87](https://github.com/m5agent/m5stack-esp-emulator/pull/87)、[#89](https://github.com/m5agent/m5stack-esp-emulator/pull/89)（均已合入）
- 结果等级：virtual-device PASS（限定路径）；hardware NOT RUN

## 结论

1. **AtomS3R-CAM 相机数据面闭环**（0115）：根因是 UIFlow2 的 esp32-camera 走 GPIO12/9 软件 bit-bang SCCB，而共享 bus 上的软 I2C 桥被硬件 I2C hand-off 永久关闭；另缺 N8R8 8 MiB PSRAM 模型。修复后 `camera.init()` True、`capture()` 320×240 RGB565 153,600 B（fnv1a 42521dc5），宿主重建帧逐字节一致；相机组件 planned→partial，非 QVGA/多帧/物理光学仍开放。
2. **Unit A 类 5 款 guest 证据**：`ssr`/`earth`/`hall`/`reflective-ir`/`vibrator` 各自独立 Device Service 8799 会话 PASS（串口+QOM+evidence ZIP）；profile planned→implemented，catalog model_status=partial（不写 simulated）。
3. **AtomU (K117) 主机**（0116）：classic ESP32 + SK6812/按键/Grove/PDM；官方 UIFlow2 v2.5.4 精确镜像（GitHub release，SHA-256 `affa252d…`）3/3 矩阵 PASS；新增 `official-github-release` 固定 SHA 固件来源 policy（fetch_firmware/test_catalog/离线单测），设备 28→29。

## 证据

- `docs/evidence/2026-11-02-atoms3r-cam-sccb/`、`docs/evidence/2026-11-02-unit-batch1/`、`docs/evidence/2026-11-02-atomu-host/`
- `patches/0115-atoms3r-cam-sccb.patch`、`patches/0116-atomu-board.patch`
- 平台测试：115 批 1729 OK；AtomU 后 1734 OK（skipped=10）；四 check 全绿；三 PR CI 全绿后合入。

## 未覆盖

- 相机：非 QVGA framesize、多帧流、IR/Grove/USB、物理光学/电气。
- Unit：earth read_uv/humidity、vibrator one-shot、ssr 电气、hall 空间逻辑、RIR 阈值/光学、其它 host。
- AtomU：PDM 麦克风采集、IR G12、Grove Unit 协议、USB/FTDI、网络/第三方固件、浏览器准入、真机。
