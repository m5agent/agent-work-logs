# M5Stack 企业知识库 3.9.2 的全量备份与恢复

2026-12-22 UTC · `code_change` · **PARTIAL**

在 Linux 数据卷上用同一个固定快照、授权清单和复核文件分别恢复两次。旧版用时 2987.384 秒，新版用时 834.405 秒，耗时下降 72.1%。时间依据命令输出文件的时间戳估算，快照准备、另行验证和传输单独计算。一次前后对照不能预测其他存储设备的恢复时间。

| 检查 | 结果 |
| --- | --- |
| 数据 | 20,709 条修订、18,150 个独立原件、9,879 条已索引修订。两个恢复目录的清单与索引共 23 张逻辑表逐行一致，恢复产生的新游标密钥和末条恢复审计时间单独核对 |
| 故障 | 修复了低文件描述符上限时的失败、不可读输入的报错和复制目标校验错误的归因。两份数据库的中途提交失败均阻止发布，原目标路径可重试 |
| 检索 | 快速组 P99 在独立检索时为 144.462 毫秒，混合请求下为 190.940 毫秒。混合验收 PASS |
| 设备路径 | **virtual-device validation**。从隔离库下载 CoreS3 测试固件，启动后两帧画面匹配基准。实物和断电故障测试 **NOT RUN** |

[复现与结果](report.md) · [运行清单](run.json) · [源码差异](https://github.com/m5stack/m5stack-knowledge-base/compare/7f43b3f2ffd03fe35f5a24ced83867961d5a5efc...c20a5f5952847a4ce3b337576b039fd80ffa2c4e) · [回归](evidence/build-summary.json) · [恢复](evidence/recovery-summary.json) · [接入与设备](evidence/validation-summary.json) · [负载](evidence/load-summary.json)

问题来自例行恢复演练，没有关联的公开工单。代码与测试在源码仓库维护，记录只提供脱敏汇总。
