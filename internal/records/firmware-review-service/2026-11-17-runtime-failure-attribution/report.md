# 分类契约与验证

原有审核会在能力准入、后端启动、应用观察多个阶段返回不确定状态。直接比较原有错误码难以区分无型号映射、运行环境缺失、明确的模型拒绝和实际 guest 异常。

审核服务用 Device Service 的只读能力查询细化已知型号准入情况。旧 Device Service 缺少能力接口时沿用设备目录证据。已验证 panic 需要同时匹配会话、设备、运行模式和 Flash 指纹。实际观察到的 watchdog 写入结构化回执，固件根因仍保留 `UNRESOLVED`。此次变更保持原审核等级和错误码，审核详情仍可以读取旧版记录。

在该版本执行 `python3 -m unittest discover -s tests`，157 项全通过。隔离审核服务以已保存固件走实际审核入队、设备运行及回执路径，验证以下五例。

| 场景 | 回读结果 |
| --- | --- |
| 未映射目标 | `unsupported_target`，未创建 guest |
| 缺少已登记设备的后端文件 | `environment_unavailable/files_missing`，未创建 guest |
| 旧版没有能力接口 | 设备目录给出 `backend_not_ready`，未创建 guest |
| Core2 原生 CPU1 watchdog | `guest_failure_observed`，同会话报告和回执 SHA 一致，固件根因待定 |
| 原版 2048 启动与 60 秒就绪对照 | `SIM_VERIFIED`，没有故障回执 |

两个实际开机用例均归档了同会话 ZIP，CRC 验证通过，停止后释放 Flash 并确认零租约。独立环境保护现有工作区和生产队列。回执包含固件、运行时、源码和证据指纹，省略所有端点、任务标识、实际会话 ID 和原始 ZIP。当前候选只完成源码合并和隔离验收。
