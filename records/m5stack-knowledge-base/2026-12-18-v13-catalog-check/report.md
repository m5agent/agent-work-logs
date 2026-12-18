# M5Stack 企业知识库 v1.3 导航与原理图样例核对报告

## 目标与范围

[规划入口](https://github.com/m5stack/m5stack-knowledge-base/blob/39b8baae37943d2be10e7bdd80cc86b05974463e/README.md)给出主机原理图查询示例。底座图和主机图同时出现在产品资料中。把两者互换会让取件验收产生错误结论。这里检验文档中的原件身份和导航，不对未开发的服务作性能或可用性判断。无运行时故障需要定位。

变更限于开发文档和验收样例。[提交](https://github.com/m5stack/m5stack-knowledge-base/commit/39b8baae37943d2be10e7bdd80cc86b05974463e)已快进至主分支，未部署服务或改变设备状态。若需回退，可基于该提交提交反向变更并重新核对目录链接与文件摘要。

## 可复核步骤

1. 用 `git show 39b8baae37943d2be10e7bdd80cc86b05974463e:README.md` 及同一修订的文档生成本地预览。使用 MarkdownIt 的 CommonMark 解析和表格扩展，将相对 Markdown 链接映射到本地 HTML。通过 Playwright 的 Pixel 7 触控配置打开 README，逐个点击导航链接，比较一级标题后返回。
2. 在[中央文件库示例](https://github.com/m5stack/m5stack-knowledge-base/blob/39b8baae37943d2be10e7bdd80cc86b05974463e/docs/FILE-CATALOG.md)读取请求和响应。核对型号 K128，类别 `schematic_pdf`，目标 `CoreS3`，角色 `mainboard`。从 [JSON 摘要](evidence/navigation-summary.json) 里的两条公开来源分别获取 PDF，检查文件头、页数、字节数、SHA-256，并与先前留存的两份原始字节逐一比较。
3. 用 `git ls-remote origin refs/heads/main` 记录当时的主分支。将来复核请以这次记录的提交为准。

## 结果

| 范围 | 结果 | 依据 |
| --- | --- | --- |
| 本地预览 virtual-device validation | PASS | 11 次点击、标题核对、返回均成功。记录了浏览器版本、视口和截图摘要 |
| 文件内容 | PASS | 主机图 1,537,792 字节、7 页。底座图 138,135 字节、1 页。仅主机图满足样例三个条件 |
| 远端引用 | PASS | [查询摘要](evidence/main-summary.json) |
| 服务实现、真实设备 | NOT RUN | 首次试点时应使用独立授权身份执行查询、取件和回读 |

摘要只保留文档相对位置、版本、浏览器配置、公开来源与结果。未附本机目录、完整图纸或原始截图。PDF 的内容一致性只适用于本次记录的版本。
