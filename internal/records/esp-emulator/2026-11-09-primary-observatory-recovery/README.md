# 正式本地展示服务恢复

| 项目 | 记录 |
| --- | --- |
| 日期 | 2026-11-09（Asia/Shanghai） |
| 结果 | `PASS`，服务恢复与只读回读 |
| 工作类型 | `service_debug` |
| 问题来源 | 用户报告本地展示服务无法访问 |
| 源码版本 | `m5agent/m5stack-esp-emulator @ dd2eb35d2e6a909992268089ddc37e27970d4a92` |
| 环境 | 原正式服务状态与本机回环监听 |

正式服务已按标准启动方式恢复，继续使用原有状态。服务返回 0 个活动会话、12 个会话配额、4 条已停止记录和 33 条设备目录记录。展示索引可用，缺口标志为 false。启动工具退出后，展示事件与会话查询仍返回 HTTP 200。

停机原因尚未定位。新 guest、固件功能、物理硬件和开机自启动为 `NOT RUN`。

- [恢复报告](report.md)
- [结构化记录](run.json)
- [脱敏观察与健康响应指纹](evidence/recovery-summary.json)
- [11 月 6 日交付记录](../2026-11-06-primary-observatory-handoff/README.md)
