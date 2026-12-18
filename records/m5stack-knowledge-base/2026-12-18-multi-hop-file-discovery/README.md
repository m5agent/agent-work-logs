# M5Stack 文件多跳检索与手册线索复核

- 日期　2026-12-18
- 类型　`report`
- 结果　`PASS`，限文档与离线资料实验。在线服务、模型和实际取件为 `NOT RUN`
- 来源　[架构变更](https://github.com/m5stack/m5stack-knowledge-base/commit/c35f78c74563465c57b30a99214809d894a7508b)，基线 `6d94be3777b413572e6ab31698f0b9a2f5eaf8a0`
- 环境　macOS，Chrome 159.0.8154.110 桌面和 Pixel 7 模拟，Python 3.13.15，SQLite 3.53.1

## 结论

[新增图示](https://github.com/m5stack/m5stack-knowledge-base/blob/c35f78c74563465c57b30a99214809d894a7508b/docs/assets/multi-hop-files.png)解释文件名没有命中时如何查产品资料、提取料号、复查文件清单。样本中 11 个手册文件名都没有“管供电”。用已指定的属性查规格，再用 AXP2101 查到一条手册引用。文件是否已归档需单独核实。

## 关键证据

- `virtual-device validation` 从首页和架构文档打开多跳图，返回后核对文件查询五种处理情形与权限表。
- 离线反例覆盖同段其他芯片、指定版本缺失、没有中间事实。没有生成下载链接。
- 12 份变更文件按固定提交从远端回读，与本地 Git 对象相同。

## 文件

[报告](report.md) · [执行清单](run.json) · [离线查询](evidence/case-summary.json) · [预览记录](evidence/navigation-summary.json) · [发布复核](evidence/published-summary.json)

本次为设计文档变更，无固件、独立补丁或产品运行时工程。可编辑图源随文档提交。

## 限制

未测试模型自动识别意图、检索质量、真实授权或文件下载。样本只说明两次查找之间有可核对的关联。
