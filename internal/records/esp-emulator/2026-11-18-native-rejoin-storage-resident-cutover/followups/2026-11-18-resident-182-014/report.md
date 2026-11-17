# Device Service 1.82 与 Reviewer 0.14 常驻切换

## 常驻切换与回读

Device Service 工作台、审核 Device Service、审核控制面已经切换。Device Service API 1.82.0 对应 `c8a40dee575b944195ed52c7f8dfb8a16a51a8cf`，Reviewer API 0.14.0 对应 `ea64e80e3d88e2761b5627545376a1de400cf34f`。核对实际运行构建、两端 OpenAPI、常驻服务文档和浏览器本地导出清单。两个 Device Service 各能回读 36 个模型和 33 个可创建模型，均可接收租约，活动会话和租约均为零。Reviewer worker 就绪，回读文件一致。本地工作台导出 2,178 个资产，清单 SHA256 为 `7192b59235d163dc8a8bf45e613dedaad194246da7c4bef7f6fd095733dcc57e`。 [常驻独立回读](evidence/resident-live-readback.summary.json)

两个 Device Service 历史分别保留 52 和 89 项，切换前后会话历史一致。Reviewer 保留 100 项审核，既有历史一致。第一次尝试因旧进程和监听状态取样不一致触发回滚。回滚后核对旧服务健康及历史。第二次等待两项退出条件均满足，再启动候选并通过实际接口和状态核对。

## 同实现原版隔离复审

使用与常驻版本相同的服务源码和原生 Xtensa 运行时，在独立实例执行保存快照 dry-run。Cardputer ADV MP3 原版的固定音频验收通过，七个窗口匹配 524 Hz 夹具。Core2 2048 原版的八次拖动均通过独立棋盘规则校验，Reviewer 的内置棋盘语义断言为 `NOT RUN`。两条功能验证均在隔离实例执行，常驻验证涵盖切换、能力和历史回读。 [原版隔离复审证据](../../../../../../records/esp-emulator/2026-11-18-mp3-2048-original-replay/report.md)

准确提交的模拟器 CI 两项作业成功，Reviewer 共 222 项测试通过。Pages 的线上站点和两组 WASM 清单仍对应既有部署，未产生新 Pages 部署。物理硬件、在线浏览器来宾和 Burner 提交均为 `NOT RUN`。 [准确提交 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44188018262)
