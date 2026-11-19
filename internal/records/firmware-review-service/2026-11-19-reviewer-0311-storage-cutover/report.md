# Reviewer 0.31.1 常驻切换与留存

## 范围

已将通过隔离验证的 Reviewer `883ccf08d8ef3f9afd111199974e57c08b09a1fd` 应用到现有审核进程。Device Service 1.99.3 的两个 macOS 角色原样读回；Linux Worker 继续使用同一持久卷与第 1 代实例。主审核端与 Linux 保存快照端就绪，Core2 四向审核和 ADV 发音档案均仍准入。该次运维未新建常驻审核或提交 Burner。应用级证据由独立运行提供。[同原版对照](../../../../records/firmware-review-service/2026-11-09-cardputer-adv-mp3-startup/followups/2026-11-19-storage-admission-507/report.md)

## 回读与清理

| 范围 | 核对结果 |
| --- | --- |
| 审核 API | 0.31.1，固定 OpenAPI 和应用源码摘要 |
| Device API | 1.99.3，两套角色及认证 Linux 接口回读 |
| 审核数据库 | 134 项、160 批次、2,499 条事件、2 个克隆绑定、0 个待处理创建 |
| 已保存证据 | 4,428 个文件共 262,464,319 字节，旧 Core2 与 ADV 停止会话的证据成员保持一致 |
| 进程和租约 | 既有设备服务与 Linux Worker 保留，审核及工作节点就绪，0 活动租约 |
| 仅测试缓存 | 回收 2 份已核对的隔离 SD 工件副本，实际可用空间增加 134,201,344 字节，原夹具及两轮证据保留 |

OpenAPI、记录和证据哈希见[部署摘要](evidence/resident-reviewer-0311.summary.json)。保留旧审核版本和数据库备份。如需回滚，沿原运行入口恢复旧审核源码和契约，再读回就绪状态与历史。真机和新的常驻业务审核属于独立验收。
