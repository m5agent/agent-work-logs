# M5Stack 企业知识库 3.5.1 和 3.5.2 的检索与审计验证

2026-12-22 UTC · `code_change` · **PARTIAL**

[3.5.1](https://github.com/m5stack/m5stack-knowledge-base/tree/e3f23a316df0c93492796b7bdfaad5369bc03594) 区分 UIFlow2 按键状态和单次事件，同时限制本地读取并发。在一组恢复副本上，加入后台读取后仍完成 90,000 次主请求，快速组 p99 为 107.9 ms。

[3.5.2](https://github.com/m5stack/m5stack-knowledge-base/tree/32c48525fd1e01b7a01e6b93706c70ff3eff7ebb) 让多个请求共享一次持久提交。另一组环境在慢写期间提高到 24 并发时完成了主请求，但快速组 p99 达 740.7 ms。两组机器和测量窗口不同。**混合负载的 200 ms 目标仍未稳定达到。**

**virtual-device validation** · CoreS3 两张启动画面与参照一致。AtomS3 在 UIFlow2 上接受按住、单击和双击输入，记录了六个方法的状态变化。实板 **NOT RUN**。

[检查方法和限制](report.md) · [运行清单](run.json) · [检索](evidence/lookup-summary.json) · [并发](evidence/performance-summary.json) · [持久化](evidence/durability-summary.json) · [固件](evidence/devices-summary.json) · [构建](evidence/build-summary.json)
