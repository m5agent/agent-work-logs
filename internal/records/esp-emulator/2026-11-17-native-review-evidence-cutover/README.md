# ESP Emulator 原生固件审核常驻服务切换

- 日期 `2026-11-17`
- 结果 `PASS`（部署与回读）
- 工作类型 `service_debug`
- 问题来源 已验收版本获准部署
- 源码版本 `m5stack-esp-emulator @ cccc83b95d4c89f043d6d6d77d21161bc5ece106`、`auto-firmware-review @ 7e1ac6801ee3e505e334253ac506c67f16ece8b0`
- 环境 macOS 常驻工作台、专用 Device Service、固件审核控制面

两套 Device Service 回读 OpenAPI 1.69.0、对应文档与能力预检，均报告 33 个可创建机型。审核程序和页面回读与源码一致。保留工作台 43 条会话、审核 Device Service 115 条会话与审核系统 95 个任务。切换未提交 Burner。

- [完整报告](report.md)
- [结构化记录](run.json)
- [常驻 API、文档与版本回读](evidence/live-readback-summary.json)
- [数据库与网页资源回读](evidence/persistence-readback-summary.json)
- [隔离原版固件及同板型探针验证](https://github.com/m5agent/agent-work-logs/blob/39b61d3d5b9037fa2178d7e0008b45ba9ec010a4/records/esp-emulator/2026-11-17-native-review-evidence-next/README.md)

原版固件功能结论沿用隔离验证的覆盖边界。本次切换未执行物理硬件和浏览器 WASM guest，未改动云端部署。无新 patch 或重建工程，固定源码与二进制指纹见回读摘要。
