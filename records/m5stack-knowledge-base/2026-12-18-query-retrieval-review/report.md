# M5Stack 知识查询、原件领取与协作权限评审报告

## 任务背景与范围

前版图示只能看到写入进度的示例，缺少日常协作所需的读权限，也没有画清文件查询与知识查询的区别。此次在[架构文档](https://github.com/m5stack/m5stack-knowledge-base/blob/6d94be3777b413572e6ab31698f0b9a2f5eaf8a0/docs/ARCHITECTURE.md)增加一问两查的示例。可选的 Embedding 帮助找属性，JEV 判断候选证据能否直接回答。查文件则只按清单与版本定位。更新[文件契约](https://github.com/m5stack/m5stack-knowledge-base/blob/6d94be3777b413572e6ab31698f0b9a2f5eaf8a0/docs/FILE-CATALOG.md)、[授权示例](https://github.com/m5stack/m5stack-knowledge-base/blob/6d94be3777b413572e6ab31698f0b9a2f5eaf8a0/docs/ACCESS-AND-FILES.md)和评估方案。没有线上故障或运行时变更。

## 执行与复核

1. 以 `git show 6d94be3777b413572e6ab31698f0b9a2f5eaf8a0:README.md` 和同一提交的说明及图形为输入。用 MarkdownIt 的 CommonMark 和表格扩展渲染本地预览，保留相对导航。Playwright 驱动 Chrome 的桌面点击和 Pixel 7 模拟触控，从首页进入架构、两幅 2560 × 1440 的预览与 SVG，再从授权示例返回权限图。两次均检查到两种写入配置。
2. 提取 SVG 的列坐标、勾选、横线与行标记，按搜片段、读全文、取原件、写文档、管理的顺序核对。进度协作对应 `11110`，读取限项目集合，写入限指定文档。单向上报为 `00010`。核对协作者显式授权和并发冲突说明。共 20 项样例与图形一致性检查。
3. 对照 `CoreS3.md` 固定版本 `d2e7c87d8d0f1070a5954e2cb158e8dc01fa0810`，在 SQLite 内存库执行 `CREATE VIRTUAL TABLE specs USING fts5(label, value, tokenize='unicode61')`，仅插入第 83、85 行的行号、标签与数值，以行号为 rowid，用 `SELECT rowid FROM specs WHERE specs MATCH ? ORDER BY rowid` 分别查询“有多沉”“产品重量”“毛重”。默认 unicode61 且不扩词，依次得到空集、第 83 行（产品重量 78.2 g）、第 85 行（毛重 100.7 g）。此实验说明两行样本上的字面差异，不能推断完整语料或模型的命中率。
4. 比对第 119 行主机图纸和清单样例，确认本地 7 页 PDF 与副本逐字节相同，长度 1,537,792 字节，SHA-256 见[样本](evidence/sample-summary.json)。资产标识、修订及解析状态为示例。
5. 用 `git ls-remote origin refs/heads/main` 对照 GitHub API。按固定提交从 Contents API 回读十份文件，解码并与 Git 对象逐字节比对。

| 层级 | 结果 | 证据 |
| --- | --- | --- |
| 导航与图像 virtual-device validation | PASS | [视口、操作路径和截图摘要](evidence/navigation-summary.json) |
| 授权和目录示例 | PASS | [逐项核对](evidence/example-summary.json) |
| 离线查询与原件样本 | PASS | [输入和输出](evidence/sample-summary.json) |
| 文档结构 | PASS | [12 份文档与 85 条相对链接](evidence/docs-summary.json) |
| 发布 | PASS | [远端回读](evidence/published-summary.json) |
| 业务服务、模型与设备 | NOT RUN | 评审稿不包含服务实现 |

## 风险与回退

未验证线上页面布局、返回数据、权限拒绝、撤权、并发更新、实际下载或模型效果。模型仍需在固定语料上对照基础检索、单独增强召回、单独重排及两者组合。若要回退，可撤销本次文档提交。无数据迁移。
