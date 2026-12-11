# CoreS3 原生 GATT 与 StickS3 原版 HID

- 日期 `2026-12-11`
- 结果 `PASS`（原生 S3 GATT/HID，virtual-device validation）· `PARTIAL`（RUNTIME-10）
- 工作类型 `code_change`
- 来源 `RUNTIME-10` 和 [StickS3 HID #203](https://github.com/m5agent/m5stack-esp-emulator/issues/203)
- 源码版本见 [运行和检查记录](run.json)。
- 环境为隔离的 esp32sim Device Service 和虚拟 LE 1M 对端。执行身份和镜像 SHA-256 见结构化记录。

## 结论

CoreS3 原控制器运行 ESP-IDF NimBLE，虚拟中心读取 `Hello World says Neil`。
StickS3 的 AirMouseS3 v1.0 原版广播 HID 服务，中心订阅，BtnA 按下和松开
分别回送 `01000000` 和 `00000000`。按键前零报告。两条路径均观察到断开后
恢复广播，证据 ZIP 在停止前取得。

## 关键证据

- CoreS3 连接串口为 `server: connect status=0`，ATT `0a1000` 收到 `0b48656c6c6f20576f726c642073617973204e65696c`。
- StickS3 HID 特征为 `0x001d`，订阅写入为 `121e000100`，来宾写确认 `13`。
- Rust、平台套件和 C6 协议回归的运行身份与结果见结构化记录。

## 文件

- [完整报告](report.md)
- [独立复核、合并和运行时标签](followups/2026-12-11-independent-review/README.md)
- [运行和检查记录](run.json)
- [CoreS3 ATT 摘要](evidence/cores3-summary.json)
- [StickS3 HID 摘要](evidence/sticks3-summary.json)
- [NanoC6 回归摘要](evidence/nanoc6-regressions-summary.json)
- 可重放的驱动和修改随源码 PR 提交。

## 未覆盖项

S3 配对、加密 ATT 和运动报告超出本次点击验收。浏览器 S3 BLE 和真机均为 NOT RUN。
