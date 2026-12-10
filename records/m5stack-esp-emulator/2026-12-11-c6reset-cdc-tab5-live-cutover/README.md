# 2026-12-11 常驻服务切换：C6 复位 / CoreS3 CDC / Tab5 授权

**Virtual-device validation**。三个常驻监听器（主 Device Service、固件复核
Device Service、局域网网关）已从平台 `762f863c` 切换到 `b389de28`，运行时
`7dfcf70e`（esp32sim 分叉 PR #60 合并提交）。

- 发布包：`b389de28bfd143d421a01e081a4f787a4fd2322b-native-20261211-c6reset-cdc-tab5`
- 回滚：发布包根目录 `sh rollback-command.txt`，恢复
  `762f863c2da9ab41ba0fedeb65a7613443630d23-native-20261210-stopwatch-reset`
- 候选九项门禁全部 PASS；首次切换因 launchd 网关重载瞬时 EIO 自动回滚，
  补齐重试后第二次应用成功。
- 详细报告：[report.md](report.md)；结构化记录：[run.json](run.json)；
  摘要：[evidence/summary.json](evidence/summary.json)

## 覆盖的合并内容

| PR | 提交 | 内容 |
| --- | --- | --- |
| #451 | `037b1dd6` | ESP32-C6 软件复位清理 Wi-Fi MAC/BB 与断电复位域 |
| #452 | `b3799f02` | CoreS3 原版 UIFlow2 菜单经 USB OTG CDC 进入 REPL；按会话 CDC 串口 |
| #453 | `6857cd75` | ESP32-S3 混杂接收标志；StickS3 原版探嗅用例 |
| #454 | `b389de28` | Tab5 启动时 C6 otadata 选择写入不再撤销云端授权 |

物理硬件、浏览器 WASM 来宾、常驻服务上的云端默认解析路径均为 NOT RUN。
