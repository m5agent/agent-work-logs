# Device Service 1.94 的 RTC 常驻回读

两个常驻 Device Service 读取到精确源码 3dae84c4cbce3671eb707f7c562973fef13df078、同一 1.94.0 OpenAPI 和新原生 QEMU。工作台保留 55 条会话，审核用服务保留 91 条会话，各项历史和服务文档回读一致。两角色已恢复接收租约，回读时均无活动会话。Reviewer 0.24.0 的应用与合同文件匹配，115 条原有审核记录及启动配置保持一致。浏览器只回读安装的静态资产。平台测试通过 2,435 项，11 项跳过。未提交 Burner。

另有一项隔离 Linux Reviewer 活动会话复验。两次容器启动均因 containerd 元数据存储文件系统只读而失败，返回 125。两次都未创建容器或来宾，也未分配新租约。活动会话恢复与 Retry 为 NOT RUN，未改动常驻服务。[脱敏回执](evidence/rollout-and-linux-blocker.summary.json)
