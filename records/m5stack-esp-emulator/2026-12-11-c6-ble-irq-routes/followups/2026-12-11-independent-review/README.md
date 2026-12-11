# RUNTIME-11 C6 RFPLL 电荷泵独立复审

- 日期 `2026-12-11`
- 类型 `pr_review`
- 层级 `PASS`（本轮虚拟设备场景），四路待查 IRQ 保持 `OPEN`
- 待审来源 [esp32sim #70](https://github.com/m5agent/esp32sim/pull/70) · [平台 #470](https://github.com/m5agent/m5stack-esp-emulator/pull/470)
- 环境 macOS arm64，隔离原生 Device Service，平台 `6474871d2468573b31c041e3e4a36d5843b58e2d`，运行时 `14db11cbdc3e99226a36394a23b15ac2b4e2a255`

NanoC6 coex 的第一次校准轮询读到 `0x04800e62`，同一租约收到 4/4
ICMP 应答与 ATT `00`。固定 NanoC6 的匹配 LTK 通过加密 ATT，
错 LTK 首包 MIC 被拒绝，来宾以 `0x3D` 断开并恢复广播。
Tab5 官方 ESP-Hosted 2.12.6 在同一连接间隔 60.300 来宾秒
两次读到 `00`。Tab5 UIFlow2 v2.5.5 默认 Wi-Fi 使用 2.0.13 sidecar，
取得 DHCP 和 DNS 应答，串口无断言。BLE-off 仍报告一次校准超时。

[报告](report.md) · [执行与交付](run.json) ·
[重排后 Device Service 摘要](evidence/rebased-device-service-summary.json) ·
[原归档路由复核](evidence/trace-audit-summary.json) ·
[独立 CLI 校准对照](evidence/mmio-replay-summary.json)

硬件、物理 RF、浏览器 BLE 来宾与源 5/6/9/10 的正向 ISR/屏蔽负控
为 `NOT RUN`。

合并

- Fork [`39fa30b1`](https://github.com/m5agent/esp32sim/commit/39fa30b1006f0455b6196576f309661dddc67677)，里程碑标签已回读。
- 平台 [`d9e17efa`](https://github.com/m5agent/m5stack-esp-emulator/commit/d9e17efa3566e175698b519e381a00a9f0b58c2b)，合并锁定 fork merge SHA。
