# StopWatch 复位修复常驻发布（762f863c）

2026-12-10 把三个常驻监听器切换到平台 `main` 的
`762f863c2da9ab41ba0fedeb65a7613443630d23`（PR #450 合并），运行时
`esp32sim 7d29ed94`。切换前 `origin/main` 即该 SHA，没有更新的合并提交。

- 结论：候选检查、切换、切换后只读复核均 PASS；本次第一次应用即成功，未触发回滚。
- 回滚目标：`241cb863…-native-20261210-uiflow-cloud`。
- 快速证据：[evidence/summary.json](evidence/summary.json)（候选检查、切换 PID、切换后网络字段与站点哈希）。

## 关键身份

| 项 | 值 |
| --- | --- |
| 平台提交 | `762f863c2da9ab41ba0fedeb65a7613443630d23` |
| esp32sim | `7d29ed945cec3066def4c1d7b05c6375e34c40d4` |
| 运行时可执行 | `5bb9be98a923494385ab6bbfb7e6ce7889df20898ed7a94482c43259a91c32ba` |
| Core P4X 可执行 | `4898c6f20f6853a38b6f9500b7ac2f3ebf5ef8e555426bdfc1ae0d9b2aa4ebeb` |
| 浏览器站点清单 | `636b67205cb979b2ee99a688cbd2b65f1aaa456f4d2e97667bdca02a0938c1d2`（2294 资产） |
| 浏览器 WASM | `9919dda3b6ddbfec44643723596487755dd2a71cd28573e675abd34b4ba2cb14` |
| 云端出站登记表 | `803441ce…`（136 条官方镜像） |

## 切换结果

| 监听器 | 切换前 PID | 切换后 PID |
| --- | --- | --- |
| 复核 Device Service（18853） | 8763 | 47006 |
| 局域网网关 | 8789 | 47097 |
| 主 Device Service（8787） | 8809 | 47132 |

复核控制进程（8790）PID 前后均为 73288。

## 回滚

发布包根目录执行：

```sh
sh rollback-command.txt
```

即 `cutover-launchd.py --rollback`，从 `backups/` 恢复上一发布包的三个启动器。
本次未使用。

## 文件导航

- [report.md](report.md)：发布包组装、候选验证、切换与切换后复核、清理与边界。
- [evidence/summary.json](evidence/summary.json)：脱敏后的结构化证据。
- [run.json](run.json)：机器可读记录。
