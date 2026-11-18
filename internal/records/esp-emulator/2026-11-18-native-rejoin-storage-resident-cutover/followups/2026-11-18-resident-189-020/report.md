# Device Service 1.89 常驻运行和历史验收

两套常驻 Device Service 从 1.88.0 切换到 1.89.0。隔离冻结包预检通过，设备目录回读为 36 个目标，其中 33 个可创建，并核对了六个 HTTP 文档及资产响应。常驻切换后分别读回发布源码、OpenAPI、文档、目录、工作器状态和历史。回滚保留前一版 1.88.0。[固定源码及接口](https://github.com/m5agent/m5stack-esp-emulator/blob/1319222e0b7439789e35fd177d50b9f0371e3f11/docs/device-service-api.md)

| 常驻角色 | 历史回读 | 健康 |
| --- | ---: | --- |
| 工作台 Device Service 1.89.0 | 52 个会话，记录一致 | 接受新租约，活动租约为零 |
| 固件审核 Device Service 1.89.0 | 89 个会话，记录一致 | 接受新租约，活动租约为零 |
| 固件 Reviewer 0.20.0 | 106 个任务，历史、OpenAPI 和页面文件一致 | 原安装版本继续运行，worker 就绪 |

最终 macOS 平台测试 2,440 项，10 项跳过。相同提交的 Linux CI 平台测试 2,440 项，11 项跳过，隔离网络策略检查通过。[最终 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44232894312)

浏览器静态资产按清单回读 2,178 个文件。CardputerDict 原版功能测试使用独立 Linux 原生会话，验证该原版的 HTTPS 发音与默认 PCM。Reviewer 保存快照、浏览器来宾和真机不在本次验收范围。Burner 提交数为零。[原版功能证据](https://github.com/m5agent/m5stack-esp-emulator/blob/1319222e0b7439789e35fd177d50b9f0371e3f11/docs/evidence/2026-11-18-cardputerdict-https/README.md) · [常驻回读摘要](evidence/resident-live-readback.summary.json)
