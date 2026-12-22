# M5Stack 企业知识库 v3.3.0 至 v3.3.1 · 附件回读与写锁恢复

2026-12-22 UTC · `code_change` · **PARTIAL**

[检索更新](https://github.com/m5stack/m5stack-knowledge-base/tree/c3d17a8b6b57f8e1db3ec4982c65292edfc78488)完成了上一轮剩余的 9 个附件判定。随后实际服务出现过原件传输中断、页图读取失败与数据库锁冲突。[修复版](https://github.com/m5stack/m5stack-knowledge-base/tree/10f7f74b49271c6e163e6b4b2abb7de982c40bf6)把请求审计的等待从读路径移开，并让后台任务在锁释放后继续处理。复测核对了 41,557 个正文页次和 36,825 个预览页次。早先的失败单列保存。

**virtual-device validation** · CoreS3 从 ROM 启动，核对两帧画面。物理硬件、持续磁盘耗尽和断电测试 **NOT RUN**。

[方法与结论](report.md) · [运行清单](run.json) · [失败与定点复测](evidence/incident-summary.json) · [全量回读](evidence/media-summary.json) · [虚拟设备证据](evidence/virtual-device-summary.json)
