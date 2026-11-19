# Device Service 1.99.4 常驻交付与接口回读

## 第一次尝试与回滚

第一轮完成 Darwin 角色的启动操作。操作端验收器复用了 Darwin 的新版 OpenAPI 摘要，用它核对保持独立版本的 Linux 角色。整体验收失败后触发回滚。实际接口回读确认两个 Darwin 角色均恢复 1.99.3，Reviewer 0.31.1 就绪，Linux 仍为 1.99.3 及第 1 代，保留两个档案。55 条工作台和 98 条审核设备历史、134 条审核任务以及待创建意图为零均通过核对。[首次回滚摘要](evidence/first-attempt-rollback-summary.json)

## 重试与实际回读

修正操作端验收器，分别按 Darwin 及独立 Linux 接口的固定版本验证。重试源提交为 2e4ecb1037e38a3d5ce47864aa0cfd54b8c2b858，冻结清单摘要为 6d7b64b76c9327bf546a1e36e755961063136144d6e41366723138731a063125。独立授权 HTTP 读回确认下列结果。

| 项目 | 回读结果 |
| --- | --- |
| 工作台 Device Service | 1.99.4，历史 55 条，活动租约 0 |
| 审核 Device Service | 1.99.4，历史 98 条，活动租约 0 |
| 两个 Darwin OpenAPI 文件 | de40f9f908869b7eb1cf9a775887acd209c75644bf44277d098659fc8defd914 |
| 工作台诊断脚本 | 75ba04522e58cfd74b7e3a55b7f7ad7328ed20cdadf16af890caddc1781efe08 |
| Linux Device Service | 1.99.3，第 1 代，原 Core2 2048 与 Cardputer ADV 发音档案就绪，活动租约 0 |
| Linux OpenAPI 文件 | 1cfe820f82c08d1295563b8f760ba1a39026661241c74170554e2732ab2cca18 |
| Reviewer | 0.31.1 就绪，保留 134 条任务和 4,428 个归档文件，待创建意图 0 |

本次诊断的行为证据来自原版抓包的 API 与 Chromium 回放。常驻检查覆盖已装资产、实际接口、持久状态和就绪结果。[独立接口读回](evidence/resident-api-readback-summary.json) · [公开行为验证](https://github.com/m5agent/agent-work-logs/blob/6b9273681772d6c9ca2a826d632bb72a603d4b99/records/esp-emulator/2026-11-14-uiflow-cloud-websocket/followups/2026-11-19-webrepl-close-observation/report.md)

## 存储与证据边界

按已完成构建清单移除 25,609 个可重建产物，分段测得可用空间累计增加 1,885,519,872 字节。独立复核重新比较 372 个受保护文件的摘要，全部一致。[缓存清理摘要](evidence/scoped-build-cache-reclaim-summary.json)

首次失败与回滚记录均保留。新来宾、授权云端连接持久性、物理硬件、远程代码执行和 Burner 均未执行。归档使用计数、摘要和角色类型，省去内部端点、路径和凭据。
