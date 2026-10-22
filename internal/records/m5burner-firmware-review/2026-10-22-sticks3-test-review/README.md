# StickS3 待审固件模拟烧录审查

- 日期：`2026-10-22`
- 结果：`FAIL`（版本声明不一致）
- 工作类型：`hardware_test`（模拟器执行）
- 对象：`sticks3 test / 2.5.1`，`deviceCodes=STICKS3`
- 环境：esp-emulator Device Service `1.1.0`；隔离虚拟 StickS3 session
- 服务端结果：`Agent审核未通过，待人工复审`；`afterStatus=PENDING`

## 结论

内容描述没有发现暴力/色情等违规文本，源 BIN 的 SHA-256 与大小也完全匹配，
StickS3 模拟烧录、启动和 UIFlow2 UI 首帧均通过。

但该版本存在**明确版本声明不一致**：

- 提交 `versionName=2.5.1`；
- BIN 文件名是 `…sticks3-v2.4.6-20260623.bin`；
- app descriptor 的 `version=V2.4.6`；
- 模拟器屏幕显示 `UIFlow V2.4.6`。

因此按“版本/设备/制品一致性”规则判 `passed=false`，转人工复审。

## 关键证据

- `evidence/hashes.json`：源 BIN、padded firmware、frame、evidence ZIP 的 SHA-256
- `evidence/firmware-analysis.json`：ESP32-S3、分区表、app descriptor
- `evidence/frame-ready.png`：模拟器 UIFlow V2.4.6 首帧
- `evidence/serial.log`：串口日志
- `evidence/evidence-manifest.json`：evidence ZIP 的 manifest
- `evidence/submission.redacted.json`：提交与服务端回执

> 未提交 evidence ZIP 本身：ZIP 内含虚拟 flash 二进制，按脱敏规则仅保留 manifest、截图和哈希。

## 未覆盖项

- 真机烧录/启动/功能：`NOT RUN`
- 网络：`NOT RUN`（服务 `network=false`）
- 触摸/按键功能：未作为本轮放行依据
