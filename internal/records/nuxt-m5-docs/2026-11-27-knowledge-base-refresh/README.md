# 2026-11-27 火山与 ESP 知识库例行刷新

| 项目 | 结果 |
| --- | --- |
| 文档源 | 本轮基线 `3a9bad3e64`，GitHub 316 篇、原理图 562 篇、UIFlow2 391 篇 |
| 火山 | 3,313 份 CSV 全部就绪，190 份变更逐字节回读一致。475 条 PDF 引用覆盖 450 份当前远端文档 |
| ESP | 3,245 个当前对象全部可见，188 个变更对象逐字节一致，根索引 3,001 条 |
| MCP 检索 | 发布后查询命中新增的 Chain DLight、Chain ENV Arduino 教程及示例正文 |
| 持久化 | 两份可提交的状态文件已推送主线 `07d8f1c8f2`，签名注册表仅保存在本机 |
| 验证边界 | 宿主端数据面通过，实机和虚拟设备为 NOT RUN |

- [执行报告](report.md)
- [运行记录](run.json)
- [发布前核验](evidence/source-and-mcp-preflight.summary.json)
- [火山远端对账和回读](evidence/volcano-refresh-summary.json)
- [ESP 回读和收敛](evidence/esp-refresh-summary.json)
- [发布后官方检索](evidence/official-search-post-refresh.summary.json)
