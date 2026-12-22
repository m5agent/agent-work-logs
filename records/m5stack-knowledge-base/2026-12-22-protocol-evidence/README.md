# M5Stack 企业知识库 3.7.0 的协议分歧与原文核验

2026-12-22 UTC · `code_change` · **PARTIAL**

[3.7.0](https://github.com/m5stack/m5stack-knowledge-base/tree/3c3184208e2a0d61a8a4c114116dffd4399a0e7c) 在查询协议时会分别检查器件、命令、字段和原文上下文，对资料中的分歧保留多处出处。153 道协议题最终都能在前五条中找到指定依据，单靠第一条能找齐的有 73 道。两组新问题首次验证分别命中 19/50 和 22/43。这些题后来用于调试，不代表新问题的准确率。

另一次涉及测试规范的独立试验仅通过 30/74 题，混合负载试验也出现吞吐不足。**virtual-device validation** 使用检索取得的 CoreS3 镜像从 ROM 启动，两个采样时刻的画面均匹配。实板 **NOT RUN**。

[方法及局限](report.md) · [运行清单](run.json) · [版本和浏览器](evidence/build-summary.json) · [证据及反例](evidence/evidence-summary.json) · [检索与回读](evidence/queries-summary.json) · [负载](evidence/load-summary.json) · [虚拟设备](evidence/devices-summary.json)
