# M5Stack 企业知识库 3.8.0 的规范与验收条件

2026-12-22 UTC · `code_change` · **PARTIAL**

[3.8.0](https://github.com/m5stack/m5stack-knowledge-base/tree/642e0e4caf3dbb17395d0501048cfffcceeec349) 可以按测试对象、操作方向、数值和审核状态查条款。遇到一问多项时，需要逐项核对引用，缺失时返回证据不足。审核状态只适用于原文条目。

第一组 74 题最初通过 30 题，第二组 60 题首次通过 23 题。经过修复后，两组回归都通过，另有 92 道其他任务的分流检查全部通过。题目后来都用于调试。独立附件实取测试暴露了语句解析和来源匹配方面的局限。

30 分钟持续测试完成 90,000 次主请求。混合负载 **FAIL**，原文读取在 180 秒内比最低要求少 52 次。

**virtual-device validation** 通过检索取得 CoreS3 镜像并在虚拟设备上从 ROM 启动，两帧画面符合预期。实板 **NOT RUN**。

[方法及局限](report.md) · [运行清单](run.json) · [测试与浏览器](evidence/build-summary.json) · [规范题和对照](evidence/requirements-summary.json) · [取件和接入](evidence/delivery-summary.json) · [协议](evidence/protocols-summary.json) · [检索与回读](evidence/queries-summary.json) · [匹配耗时](evidence/matching-summary.json) · [负载](evidence/load-summary.json) · [虚拟设备](evidence/devices-summary.json)
