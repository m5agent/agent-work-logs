# Cardputer-ADV CUSTOM Units 与 StopWatch BLE 发布构建复验

平台 `c3e3587f08ea794251cddf5aba9377279596ebd9`，运行时 `34b906aac13746f58440e2ad27d3a2b67a12da5c`。独立 Device Service 完成 24/24 项验收（virtual-device validation）。

- Cardputer-ADV 官方 UIFlow2 v2.5.5 的 Joystick2 驱动读回两组注入坐标与按键状态。I²C `0x63` 数据、来宾输出和帧同时通过。
- 相同板卡的 `port_id: ext` 返回 HTTP 409，活动会话和租约均为零。
- StopWatch 官方 UIFlow2 v2.5.5 通过原生 S3 BLE 准入。虚拟中央连接，读取 `SDK_BLE_VALUE` 后断开，来宾恢复广播。
- 详情见 [复验报告](report.md)、[运行清单](run.json) 和 [虚拟设备证据摘要](evidence/virtual-device.summary.json)。
