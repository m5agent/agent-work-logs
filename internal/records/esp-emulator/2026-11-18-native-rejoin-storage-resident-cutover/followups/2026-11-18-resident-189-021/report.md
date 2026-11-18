# Reviewer 0.21 与 Emulator 文档的协调切换

平台常驻内容切至主分支提交 0e376abc91ddf8252eb565cb1b54204be8e1f089，保持 Device Service 1.89.0 原 OpenAPI 和两套原生运行时。Reviewer 安装 ecc8cfc3aadd5b2ae0289171784d2abac91bf855 的 0.21.0，保留配置和审批开关及旧版回滚资产。Reviewer OpenAPI 按主分支与冻结包核对。常驻 Reviewer 通过 /api/health、/api/stats、实际运行文件和工作器验证。另核对切换后的两个 Device Service 角色身份。[固定主分支接口](https://github.com/m5agent/m5stack-esp-emulator/blob/0e376abc91ddf8252eb565cb1b54204be8e1f089/docs/device-service-api.md)

| 角色 | 保留历史 | 回读 |
| --- | ---: | --- |
| 工作台 Device Service | 52 个会话 | 历史与文档一致，零活动租约 |
| 固件审核 Device Service | 89 个会话 | 历史与文档一致，零活动租约 |
| Reviewer 0.21.0 | 107 个任务 | 历史和运行文件一致，health/stats 可读，worker 就绪 |

两个 Device Service 目录均为 36 个设备、33 个可创建。五份服务文档与发布包字节一致，浏览器静态资产回读 2,178 个。Python 3.9 和当前 Python 下 Reviewer 单测各 269 项通过，Emulator 文档检查 51 项通过。主分支 CI 平台契约与网络命名空间策略均通过。原版 CardputerDict 保存快照在隔离 Linux 验收，浏览器来宾及真机未执行，Burner 提交数为零。[主要 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44236584916) · [原版功能摘要](https://github.com/m5agent/m5stack-esp-emulator/blob/0e376abc91ddf8252eb565cb1b54204be8e1f089/docs/evidence/2026-11-18-cardputerdict-https/reviewer-saved-snapshot-summary.json) · [运行回执](evidence/resident-live-readback.summary.json)
