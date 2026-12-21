# M5Stack 企业知识库 v2.1 至 v2.2.4 统一检索与文件定位

- 日期为 2026-12-21 UTC。类型为 `code_change`。总体 **PARTIAL**。
- 目标是用同一个入口查询产品规格、公开教程和授权服务指南，并能按修订取回原文。任务来自[知识库项目](https://github.com/m5stack/m5stack-knowledge-base/tree/99342c825c39991427b53debf5646d38ecd2b0ba)，没有独立议题。
- 使用 Linux、SQLite FTS5、Python 3.11 至 3.14、HTTPS、MCP、浏览器和 CoreS3 虚拟设备。

## 结论

在 v2.2.4 试点中，自动检索通过 239/295 项，本地检索通过 183/295 项。型号和版次联合询问原有 6 处偏差，同组 60 对协议回放修复后没有偏差。服务网关恢复后，检索依然存在找错段落、无证据仍返回结果和高负载排队问题。

## 关键证据

- [来源同步与问题回读](evidence/guide-sync-summary.json)和[字段与版次](evidence/variant-summary.json)分开统计来源、文档、段落和取件。
- [检索评测](evidence/retrieval-summary.json)、[网关诊断](evidence/gateway-summary.json)及[持续负载](evidence/capacity-summary.json)保留上游超时、恢复与客户端溢出。
- [版本回归](evidence/regression-summary.json)、[读者和管理操作](evidence/reader-access-summary.json)、[恢复演练](evidence/source-recovery-summary.json)记录适用版本。
- [虚拟设备验证](evidence/virtual-device-summary.json)核对 CoreS3 示例源码、领取字节、ROM 启动与两帧显示。

## 文件和限制

[完整报告](report.md)包含运行步骤、适用范围及回退方法。[结构化记录](run.json)对应分层结论。[证据](evidence/)为脱敏摘要，逐项保留源文件长度、采集时间和摘要。代码和测试已直接纳入源仓库，不另附补丁。私有题面、身份和拓扑不公开。没有进行实体硬件测量。
