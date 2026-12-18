# M5Stack 文件多跳检索与手册线索复核报告

## 目标与设计变更

前版展示固定候选重排，没有画出文件名未命中后如何继续查。设计在[检索架构](https://github.com/m5stack/m5stack-knowledge-base/blob/c35f78c74563465c57b30a99214809d894a7508b/docs/ARCHITECTURE.md)中增加逐轮判断和新一轮查询，在[文件契约](https://github.com/m5stack/m5stack-knowledge-base/blob/c35f78c74563465c57b30a99214809d894a7508b/docs/FILE-CATALOG.md)区分目录无命中、候选不确定、仅有线索、无权限等情况。明确候选排序不能取代文件身份和版次校验。没有线上故障或运行时变更。

## 复核方法与结果

1. 按 `git show c35f78c74563465c57b30a99214809d894a7508b:docs/ARCHITECTURE.md` 及同一提交的首页、权限表、文件契约和图形，在本地用 MarkdownIt 生成 CommonMark 预览，启用表格。用 Playwright 驱动桌面 Chrome 与 Pixel 7 模拟触控。两次都从架构文档进入三张图，从多跳图返回，检查文件契约的五种情形和授权示例，再从首页直接打开多跳图。
2. 取 `static/zh_CN/core/CoreS3.md` 快照 `d2e7c87d8d0f1070a5954e2cb158e8dc01fa0810`。按第 68–85 行建立 SQLite 内存表 `facts(line, label, value)`，按第 312–322 行建立 `refs(line, subject, filename, confirmed_version)`，版次未经确认，保持空值。执行 `select line from refs where instr(filename, ?) > 0`，参数“管供电”，无匹配。
3. 手工设定“管供电”对应“电源管理芯片”。按 `select * from facts where label = ?` 查到第 75 行，再将结果值 AXP2101 作为 `select * from refs where subject = ?` 的参数，唯一匹配第 319 行。第 109 行另有 IO 拓展芯片 AW9523B，不能凭同段出现选取第 321 行。手册按已登记线索模拟，无下载地址。
4. 追加 `confirmed_version = ?` 并指定 v2.0 时没有结果。改查以太网 PHY，样本没有对应属性，停止追查。两项均不得补造文件或下载地址。
5. 用 `git ls-remote origin refs/heads/main` 对照 GitHub API，逐一读取固定提交的 12 份变更文件并与本地 Git 对象比对。

| 验收层级 | 结果 | 证据 |
|---|---|---|
| 本地预览 virtual-device validation | PASS | [操作与截图摘要](evidence/navigation-summary.json) |
| 离线数据行为 | PASS | [两跳、干扰项和无命中](evidence/case-summary.json) |
| 授权样例与文档 | PASS | [权限格](evidence/example-summary.json)和[结构](evidence/docs-summary.json) |
| 交付 | PASS | [文件回读](evidence/published-summary.json) |
| 服务、授权执行、模型、下载和物理设备 | NOT RUN | 本次未实现后端 |

## 边界与回退

人工规则只验证从中间事实到文件引用的过程。自动映射、JEV 与 Embedding 的效果仍需[独立对照](https://github.com/m5stack/m5stack-knowledge-base/blob/c35f78c74563465c57b30a99214809d894a7508b/docs/EVALUATION.md)。撤销上述文档提交即可回退，无需迁移数据。
