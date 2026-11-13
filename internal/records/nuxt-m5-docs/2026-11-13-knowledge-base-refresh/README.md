# nuxt-m5-docs 知识源与知识库更新

- 日期：2026-11-13
- 结果：PARTIAL（本轮来源更新、远端同步与回读完成；历史原理图全目录验证受缺失资源清单限制）
- 工作类型：infra_baseline
- 问题来源：用户要求拉取最新仓库并刷新全部知识源
- 源码版本：nuxt-m5-docs @ 8ab9ea68d4900c684185961ef2c76aaa7d39be5b；本轮安全状态提交 @ 7219cc9286c39b463da84053deee40bc234625db
- 环境：macOS 工作站；仓库 Python 虚拟环境；知识库服务远端清单、文档 URL 与对象存储回读

## 结论

主仓库快进到远端最新提交；GitHub 文档、原理图与 UIFlow2 三路来源均检查并刷新。火山结构化文档 3,254 份与 PDF 去重记录 449 份均在远端就绪；本轮 349 份 CSV 与 ESP 341 个对象逐字节回读一致，ESP 根索引也与本地一致。历史原理图全目录 dry-run 仍为 PARTIAL，未覆盖本轮新增的 3 个产品；本轮 3 个新增产品均独立通过 schema 与重复发布检查。

## 关键证据

- 来源快照：evidence/source-refresh-summary.json
- 知识库清单、处理状态和字节回读：evidence/knowledge-sync-summary.json
- 原理图验证、验证边界与内部凭据风险摘要：evidence/validation-summary.redacted.json

## 文件

- report.md：完整报告
- run.json：结构化记录
- evidence/：脱敏摘要证据

## 未覆盖项

- PDF 文档内容未逐字节回读；已核对远端覆盖、就绪状态、索引点及零变更 dry-run。
- 历史原理图全量检查因 533 条旧记录缺少本地资源清单而未完成。
- 在线问答、硬件与虚拟设备均 NOT RUN。
- 注册表仍在本地更新，但因其中含签名对象 URL 未纳入提交；静态服务凭据与签名 URL 风险待独立整改。
