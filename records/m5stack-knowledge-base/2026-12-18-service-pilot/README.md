# M5Stack 企业知识库试点与原件交付

- 2026-12-18 · `code_change` · `PARTIAL`
- [交付目标](https://github.com/m5stack/m5stack-knowledge-base/blob/c35f78c74563465c57b30a99214809d894a7508b/docs/ROADMAP.md)涵盖文件检索、授权取件、原文取证和恢复。
- [服务版本 ad1446d](https://github.com/m5stack/m5stack-knowledge-base/tree/ad1446d18bf164df670ce2c42a7f25ff4a1dfd24) 使用 Python 3.12、FastAPI、SQLite FTS5 和本地文件存储。通过 HTTPS、MCP 与浏览器验证，另用 esp32sim 回放隔离库交付的固件。

## 结论

网页、HTTP 和 MCP 均能按权限查找并领取指定版本。709 条记录中，698 份可下载原件在两条协议路径分别校验通过，11 条手册线索没有原件链接。30 条标注事实逐项通过。另有 20 个历史问题，其中 13 个能直接引用单项规格，3 个明确缺证，1 个保留来源冲突。

## 关键证据

- [交付与引用](evidence/pilot-summary.json)含浏览器、18 个合成文件请求、真实原件与 20 题逐项结果。
- [检索](evidence/retrieval-summary.json)、[模型对照](evidence/models-summary.json)、[修订与协作](evidence/revisions-summary.json)、[负载](evidence/performance-summary.json)分别报告，保留初测失败。
- [虚拟设备](evidence/firmware-summary.json)核对同一份 16 MiB 显示例程的两次 ROM 启动、原始帧摘要和对照结果。

## 文件与限制

见[完整报告](report.md)和[结构化记录](run.json)。可复建服务与测试程序均在上述项目提交中，未另附补丁或源代码副本。固定试点数据量有限。加密手册正文、未授权资料与生产流量不在通过范围内。设备结果为 virtual-device validation，实机为 `NOT RUN`。
