# 常驻审核版本核对

- 日期 2026-11-16
- 结果 PARTIAL，服务健康已验证，运行源码与运行时存在版本差距
- 工作类型 service_debug
- 证据 [审计报告](report.md)、[运行记录](run.json)、[只读摘要](evidence/live-version-summary.json)

工作台、审核前端、审核专用设备后端均健康。后端仍使用修复前的原生 Xtensa，审核专用后端 C6 亦落后。后台控制面文件与旧 main 一致。两个活跃 OpenAPI 文件都缺少新偏移错误。隔离测试结果已单独归档，部署待授权。
