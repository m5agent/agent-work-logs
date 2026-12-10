# NanoC6 Wi-Fi/BLE 共存 RUNTIME-02 R1

- 日期 `2026-12-11`
- 对象 ESP32-C6 NanoC6 与 ESP-IDF v5.5.5 共存夹具
- 验证方式 virtual-device validation，原生 Device Service 加独立 CLI MMIO 探针
- 结果 协议数据面通过，精确 DHCP 租约门槛 FAIL
- 边界 物理 RF、共享 airtime、浏览器 WASM、其他固件均为 NOT RUN

虚拟 WPA2 AP 分配 `10.0.2.15`。来宾先收到 ICMP seq 1，BLE 完成连接、
读取 `00` 后，来宾继续收到 seq 2、3、4，随后中心断开。计划要求的租约为
`192.168.4.2`。两种地址都属于可复现的合成测试网络。

[执行报告](report.md) · [机器记录](run.json) ·
[会话与哈希](evidence/summary.json) · [MMIO 探针](evidence/probe-summary.json) ·
[夹具补丁](patches/0001-nanoc6-coex-fixture.patch)

## 校正轮

[以 DHCP ACK 与网关为准的三会话复验](followups/2026-12-11-dhcp-ack-gateway/README.md) · PASS
