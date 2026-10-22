# Device Service network and BLE sessions

- 日期：`2026-10-22`
- 结果：`PASS`（独立 network lane；真机 `NOT RUN`）
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ e4b8d61`
- 后续提交：`0458f2c`、`4cd8c75`、`9d82ae2`、`bb0c5b3`、`202c836`
- 环境：Device Service、`esp-emu 0.50.0`、ESP-IDF `v5.5.5`、Bumble `0.0.236`

## 结论

Device Service 现在支持一次性 `runtime=network` 会话，复用隔离的 network
lane 执行固件并保留串口、BLE peer、`evidence.json` 和证据 ZIP。租约支持
`wait_for_completion=true`；会话快照分别报告 `runtime=network`、网络结果、
`display_available=false` 和 `device_state_supported=false`。

实际通过 Device Service API 验证：

- StickS3：WiFi 关联、DHCP、受控 HTTP/TCP 完整下载 PASS；
- CoreS3：同一 ESP32-S3 firmware 路径 PASS；
- NanoC6：ESP32-C6 firmware 路径 PASS；
- Nesso N1：同一 ESP32-C6 firmware 路径 PASS；
- StickS3 UIFlow2：外部 Bumble 扫描、连接、GATT、订阅、写入和 guest callback PASS。
- StickS3 UIFlow2 同实例：BLE GATT 与 WiFi 关联/DHCP 同时 PASS。
- NanoC6 ESP-IDF coexist：WiFi 保持连接期间 Bumble scan/connect/GATT
  write/readback PASS。

同时修复 UIFlow2/BLE ELF 上传上限至 64 MiB，并新增 `/sessions/{id}/network`
与网络证据打包。

## 固件下载

`fetch_firmware.py` 现在先查询公开 M5Burner 当前版本，再生成 CDN URL；
StickS3 v2.5.3 实测下载 8,384,512 bytes，
SHA-256 `c45d4514e21d94a6c069185e08f05851c75b4747d354c1423decdefa625e1dd3`。

## 验证

- 平台单测：100/100 PASS
- OpenAPI YAML：PASS
- runtime coverage：PASS
- peripheral catalog：PASS
- Device Service CoreS3 HTTP session：PASS
- Device Service NanoC6/Nesso N1 HTTP sessions：PASS
- Device Service StickS3 BLE session：PASS
- Device Service StickS3 同实例 WiFi+BLE session：PASS
- Device Service NanoC6 WiFi/BLE coexist session：PASS

## 未覆盖

- 真机 WiFi/BLE：`NOT RUN`
- Core2 ESP32 LX6：`NOT RUN`
- 受控端口 53 resolver、pcap/egress policy：`NOT RUN`
- 公网、TLS、云服务：`NOT RUN`
