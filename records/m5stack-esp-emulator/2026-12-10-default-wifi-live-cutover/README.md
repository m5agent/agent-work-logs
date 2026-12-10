# 原生默认 Wi-Fi 常驻服务切换

- 日期 `2026-12-10`
- 结果 `PASS`（常驻切换与只读复核），物理硬件 `NOT RUN`
- 工作类型 `deployment`
- 平台 `f3f88f2e907ffdaf0b03000e45dc894999fb9a53`（PR #447 合并提交）
- 运行时 `6647ee1b0f923af638447b461299b08086451a7a`

把常驻的 Device Service（8787）、固件复核 Device Service（18853/18787）和局域网网关
（LAN 8787、HTTPS 18788、18787）切换到包含 PR #447 的发布包：原生会话默认启用受限虚拟 AP。
候选先在代理端口独立验证，再在三个常驻监听器空闲时切换；前两次切换尝试因验证脚本自身的
检查条件错误自动回滚，修正后第三次应用成功。

- [执行报告](report.md)
- [结构化记录](run.json)
- [候选检查摘要](evidence/candidate-check-summary.json)
- [切换摘要](evidence/cutover-summary.json)

## 关键结论

| 项 | 值 |
| --- | --- |
| 新发布包 | `f3f88f2e…-native-20261210-default-wifi` |
| 切换前常驻包 | `4fb930cf…-native-20261210-wdt-c6bleconn` |
| 回滚 | 新发布包内 `sh rollback-command.txt`，恢复切换前启动器 |
| 站点清单 SHA-256 | `1b2a70e3b729889e4054cb9e04fc8e086bb7cca0c7d89143abdbdd64a4fa6fee` |
| 浏览器 WASM SHA-256 | `2252eeb7b185ce03d3ecf9610266f1180175832af3e770c36205730f644c2818` |
| 默认受限站点 | 45 款中 42 款；例外 CardputerZero、CoreMatrix、Core P4X |

## 限制

- 物理硬件、射频、宿主 NAT 与互联网出口 `NOT RUN`。
- 切换后只做只读检查和候选抽样会话，未重跑 45 款全矩阵。
- 复核服务的功能任务（提交/评审）未主动触发，避免制造用户可见流量。
