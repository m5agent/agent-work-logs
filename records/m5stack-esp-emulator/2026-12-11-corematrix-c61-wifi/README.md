# CoreMatrix 原生 Wi-Fi STA

- 日期 `2026-12-11`
- 结果 `PASS`，virtual-device validation
- 工作类型 `code_change`
- 任务 NET-08 CoreMatrix C61
- 源码 平台 `be705583e6a7f68dab55c48da04d9ba94a33291c`，esp32sim `df769da4994bd1ac09cebb70176b2f23cc311ed6`
- 环境 隔离原生 Device Service、C61 rev100 ROM、受限虚拟 AP

## 结论

官方 UIFlow2 v2.5.5 经原版启动关联虚拟 AP，取得 DHCP 租约，完成来宾 DNS 和受控 SNTP。显式离线、NVS 保存与 `machine.reset()`、保存配置优先级均通过。原版 v2.5.4 的离线点阵和 USB REPL 通过回归。

## 关键证据

- 原镜像 SHA-256 `5771534cb16108d9333f62c2e249830f9b6e13811ece472a9f639e9371e3cf38`。
- 原生 runtime SHA-256 `17716f6924297219f59a3a25d24a3b66af468b7b2f5d6bd80de22ef7e32f1d92`。
- 同会话串口 `STAT_GOT_IP`、`NET08_NTP 48 LOCL net08ntp`，抓包 `a41081c08c12efed03c899bb9e8b00185bc209f9d9fc357e0673f0be51feced2` 记录四步 DHCP。
- 离线复位原因码 12，来宾输出 `NET08_NVS True True`，无捕获或租约。

## 文件

- [实现、复现、门禁与验证边界](report.md)
- [执行记录](run.json)
- [固件、运行时与脱敏同会话证据](evidence/native-station-summary.json)

## 未覆盖项

真机和物理 RF、CoreMatrix BLE、浏览器 Wi-Fi 来宾、官方云端配对为 `NOT RUN`。本轮验收复用受限 AP，并关闭云端出站。
