# M5Stack 知识查询、原件领取与协作权限评审

- 日期　2026-12-18
- 结果　`PASS`，限评审图、文档导航和离线数据复核。服务与模型执行为 `NOT RUN`
- 类型　`report`
- 来源与版本　[评审变更](https://github.com/m5stack/m5stack-knowledge-base/commit/6d94be3777b413572e6ab31698f0b9a2f5eaf8a0)，基线 `f817501368180010bff121054748d755aeebce0e`
- 环境　macOS，Chrome 159.0.8154.110，桌面和 Pixel 7 模拟，SQLite 3.53.1

## 结论

[查询与取件详图](https://github.com/m5stack/m5stack-knowledge-base/blob/6d94be3777b413572e6ab31698f0b9a2f5eaf8a0/docs/assets/query-and-retrieval.png)分开展示检索原文证据和查询文件清单，说明可选模型何时参与。[权限图](https://github.com/m5stack/m5stack-knowledge-base/blob/6d94be3777b413572e6ab31698f0b9a2f5eaf8a0/docs/assets/knowledge-base-architecture.png)列出进度协作与单向上报两种写入配置。

## 关键证据

- `virtual-device validation` 在本地预览从文档进入两张图，打开矢量版本并返回，复查权限表。核对六行共 30 格。
- 对两条重量记录做离线 FTS5 字面查询。口语未命中，两种精确标签各命中预期的一条。原理图样本与清单摘要一致。
- 远端按固定提交回读的十份文件均与本地 Git 对象相同。

## 文件

[报告](report.md) · [运行清单](run.json) · [预览记录](evidence/navigation-summary.json) · [权限样例](evidence/example-summary.json) · [离线复核](evidence/sample-summary.json) · [回读](evidence/published-summary.json)

仅修改文档与图表。图源随文档提交，无独立补丁、固件或运行时工程。

## 未覆盖项

没有运行后端、真实授权、文件传输、模型、客户端接入或物理硬件测试。
