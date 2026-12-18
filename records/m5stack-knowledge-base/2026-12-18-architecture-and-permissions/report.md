# M5Stack 企业知识库架构图与授权示例核对报告

## 要回答的问题

评审者需要区分按版本取回文件和从内容索引获取证据，并判断一种授权能否隐含其他权限。例如，只能写入一篇进度文档的身份，默认没有回读权限。此次更新限于 [README](https://github.com/m5stack/m5stack-knowledge-base/blob/f817501368180010bff121054748d755aeebce0e/README.md)、[架构说明](https://github.com/m5stack/m5stack-knowledge-base/blob/f817501368180010bff121054748d755aeebce0e/docs/ARCHITECTURE.md)、[权限说明](https://github.com/m5stack/m5stack-knowledge-base/blob/f817501368180010bff121054748d755aeebce0e/docs/ACCESS-AND-FILES.md) 和图表。没有待定位的生产故障。

## 复核方法与结果

1. 以 `git show f817501368180010bff121054748d755aeebce0e:README.md` 和同一提交的两份说明、两种图形为输入。用 MarkdownIt 的 CommonMark 解析和表格扩展生成本地预览，保持相对链接。用 Playwright 驱动 Chrome，桌面点击和 Pixel 7 模拟触控分别执行一次。两次都从 README 及架构说明进入图形，返回后再从权限表打开 SVG。
2. 按 SVG 五列的横坐标复原各行勾选和横线，和权限表、行内授权标记逐格比对。列序为搜片段、读全文、取原件、写文档、管理。产品问答与进度回写两行组合后，能查产品片段并限写指定文档，没有原件权限，也没有隐含的回读权。文档示例和图形结构共 17 项核对通过。
3. 比对 K128 样例的文件名、摘要和原件状态。读取同一摘要的主机 PDF 确认 7 页，检查产品文档快照中 CoreS3 的第 69 行。资料核对不测量硬件容量。
4. 用 `git ls-remote origin refs/heads/main` 对照 GitHub main。首次直接用命令行回读 PNG 时出现 `short source buffer`，改用 GitHub Contents API 的 Base64 数据，按指定提交解码五份文件，与对应 Git 对象逐字节相同。原始失败与复核结果见[远端摘要](evidence/published-summary.json)。

| 层级 | 结果 | 证据 |
| --- | --- | --- |
| 导航与图像 virtual-device validation | PASS | [视口、操作路径和截图摘要](evidence/navigation-summary.json) |
| 权限与取件样例 | PASS | [逐项数据核对](evidence/example-summary.json) |
| 文档结构 | PASS | [12 份文档与 80 条相对链接](evidence/docs-summary.json) |
| 产品运行与设备 | NOT RUN | 本次为设计评审，未接入实际服务 |

## 范围与回退

示例只说明预期策略。上线前还需用不同身份验证拒绝、撤权、条件更新和下载。证据为本次操作摘要，省略环境路径，保留截图及输入摘要。替换图形时应同时更新 PNG、SVG 和示例表，必要时可撤回上述文档提交，无数据库迁移。
