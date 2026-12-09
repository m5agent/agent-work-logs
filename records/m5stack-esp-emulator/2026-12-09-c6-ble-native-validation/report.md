# C6 BLE 合并版原生虚拟设备验证

# 执行结果

在 macOS arm64 上用平台锁定的运行时和 service control patch 执行 `CARGO_BUILD_JOBS=4` 的 Cargo release build。使用 `scripts/bootstrap-esp32sim-runtime.py` 构建原生运行时并核对 ROM，使用 `platform/tools/build_public_site.py` 重建静态资源。

| 路径 | 观察 |
| --- | --- |
| Device Service · NanoC6 | 原版 Zigbee 固件从 C6 ROM 冷启动，串口报告 `Initialize Zigbee stack`。 |
| Device Service · Tab5 | UIFlow2 v2.5.5 到达 720×1280 主页，OCR 识别版本、Tools 和 ADC。 |
| Device Service · CoreS3 | 320×240 彩色帧，538 种颜色。 |
| Device Service · Core P4X | Units API 枚举 Joystick2，Port A 注入后，Wire 探针读出 x=1234、y=-2345、button=0。 |
| 原生 CLI · Unit C6L | 原版 MeshCore v1.19.0，2 秒虚拟时间内信道 37、38、39 分别收到 27 个 ADV_IND，BT MAC 源 4 中断共 81 次，无来宾重启。 |

Device Service 走 artifact 上传、merged firmware intake 和 esp32sim session，取串口、controller report、可用帧及 ZIP 后用 `purge=0` 停止。Unit C6L 走 `--chip c6 --board m5stack-unit-c6l --boot rom --flash-mb 16 --ble full --ble-observe --max-seconds 2 --timeout 30s --no-dump`，ROM 和原版合并固件 SHA-256 见摘要。摘要省略本机路径、会话标识和广播地址。固件构建和设备入口见 [C6 BLE 设备用例](https://github.com/m5agent/m5stack-esp-emulator/blob/38546587ca5afddd9f154cde9d3a2d5005ab7bf7/tests/firmware/esp32c6_ble_advertising/README.md)。

Pages 已发布板卡 pin 与 WASM 字节均一致，同 base path 导出有三份目录资产差异。Device Service C6 BLE、来宾 WASM、主动扫描、BLE 连接、CCM 和物理 RF 未运行。
