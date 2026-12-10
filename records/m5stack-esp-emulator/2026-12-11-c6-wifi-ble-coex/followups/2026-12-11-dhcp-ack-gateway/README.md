# NanoC6 R1 DHCP ACK 与网关校正

**校正轮 PASS（virtual-device validation）。** 首轮按 SoftAP 子网假设核对
`192.168.4.2`，原判据 FAIL 保留。esp32sim 原生 AP 的实测租约为
`10.0.2.15`，ACK router 为 `10.0.2.2`。新夹具 ping 该网关，
校验同会话 ACK 与 UART0 的租约、ICMP 端点与双向抓包。

同固件的共存、无 BLE、无 Wi-Fi 三条会话分别通过。共存会话中，来宾在
ICMP seq 1 后建立 BLE 链路，中心收到 ATT `0b 00`，来宾继续收到
ICMP seq 2、3、4。单路 UART0 启动计数全部为一，各自停止前保存 ZIP。

[原轮记录](../../README.md) · [报告](report.md) · [机器记录](run.json) ·
[复验证据](evidence/summary.json) · [MMIO 探针](evidence/probe-summary.json)
