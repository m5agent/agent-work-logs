# Device Service 1.88 常驻上线与历史回读

两套常驻 Device Service 由 1.87.0 切到 1.88.0，Reviewer 按现有 0.20.0 重新启动。切换前由独立实例校验冻结包，设备目录 36 个目标、33 个可创建。冻结包也独立通过真实 HTTP 重置和新定时返回。设备服务源码、OpenAPI 和实际 Xtensa 运行时对应到同一发布清单。[源码及文档](https://github.com/m5agent/m5stack-esp-emulator/commit/210c7bcca94c9066f7b839778db25519376879df) · [最终 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44226763039)

最终完整原生矩阵 70 项通过，51 项文档检查和四项清单校验通过。macOS 平台测试 2,437 项，2,429 项通过，8 项跳过。最终 Linux CI 平台测试 2,437 项，2,426 项通过，11 项跳过。网络命名空间检查通过。保留首个 CI 的旧 loader mock 失败记录，后续提交修正测试预期后重新验收。[首个 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44225725219)

| 常驻角色 | 保留历史 | 回读结果 |
| --- | ---: | --- |
| 工作台 Device Service | 52 个会话 | 1.88.0，API、文档、目录、历史一致，活动租约为零 |
| 固件审核 Device Service | 89 个会话 | 1.88.0，API、文档、目录、历史一致，活动租约为零 |
| 固件 Reviewer | 106 个任务 | 0.20.0，OpenAPI、页面资源和既有任务一致，worker 就绪 |

本次回读了 2,178 个浏览器资产。浏览器运行时没有执行新 RTC 来宾测试，物理设备也留待独立验证。切换前的版本和带历史的备份用于回滚。此次切换与隔离复验均未向 Burner 提交。[常驻回读摘要](evidence/resident-live-readback.summary.json)

清理了未启用且通过空闲与引用检查的失败 CI 暂存包，计 1,204,468 KiB。此前清理了已过期的隔离会话 Flash，计 967,160 KiB。原件、原始日志、ZIP、发布清单、失败取证和回滚包仍可查验。
