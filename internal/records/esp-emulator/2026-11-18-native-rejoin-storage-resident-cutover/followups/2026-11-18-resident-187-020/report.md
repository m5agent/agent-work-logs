# Device Service 1.87 常驻上线与历史回读

两套常驻 Device Service 使用已发布原生 GPIO 浅睡构建，API 从 1.86.0 更新到 1.87.0。Reviewer 重新启动，继续运行 0.20.0。切换前用独立服务验证同一源目录与 OpenAPI，设备目录 36 个目标、33 个可创建。完整 70 项原生矩阵通过。本机平台测试 2433 项，2425 项通过，8 项跳过。相同公开提交的 GitHub Actions 平台和网络命名空间检查通过。[公开构建及文档](https://github.com/m5agent/m5stack-esp-emulator/commit/d25eae8db848918e9cafebc127a53a0f989941d4) · [同提交 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44219891753)

首次尝试在服务变更前停止。Reviewer 版本相同导致旧版与候选 OpenAPI 文件名重合。修复私有发布准备流程，将两份校验文件区分为基线和候选并重新取得历史备份。第二次切换成功。保留切换前的发布包和带历史的备份供回滚。

| 常驻角色 | 保留历史 | 回读结果 |
| --- | ---: | --- |
| 工作台 Device Service | 52 个会话 | 1.87.0，API、文档、目录、历史一致，活动租约为零 |
| 固件审核 Device Service | 89 个会话 | 1.87.0，API、文档、目录、历史一致，活动租约为零 |
| 固件 Reviewer | 105 个任务 | 0.20.0，OpenAPI、页面资源和既有任务一致，worker 就绪 |

浏览器发布资产清单逐项核对。真实原版与 ESP-IDF 探针使用隔离原生会话验收，相关 ZIP、串口和运行时身份保存在公开里程碑。物理设备及浏览器运行时的 GPIO 浅睡保持未验证。切换和隔离复验均未向 Burner 提交。[常驻回读摘要](evidence/resident-live-readback.summary.json)
