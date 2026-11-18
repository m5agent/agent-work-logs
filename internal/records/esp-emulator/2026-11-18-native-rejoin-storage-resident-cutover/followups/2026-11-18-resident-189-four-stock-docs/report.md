# 常驻 Device Service 文档交付读回

本次文档记录对应原版 Core2 2048、NC1020、Nesso N1 RFID 和 Tab5 v2.5.4
的各自验证。模拟器源码使用已发布的 `174c6d42048bf12f315e8b572948f17638d0bb77`。
[证据台账](https://github.com/m5agent/m5stack-esp-emulator/blob/174c6d42048bf12f315e8b572948f17638d0bb77/docs/validation-ledger.md)

隔离发布包同时核对上一版与候选的设备目录、现有原生二进制、浏览器资产和
OpenAPI。新旧两组 HTTP 对照均通过，两个隔离服务正常退出。候选文档采用
相同的 1.89.0 Device Service 契约。主分支的平台和网络命名空间检查均通过。
[主分支 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/44245652020)

等待正在执行的一条审核进入 `done` 后，用空闲检查和原有历史副本控制切换。
然后逐项核对两套 Device Service 现有记录、租约状态、当前 API、五份服务文档
和 2,178 个浏览器资产。Reviewer 0.21.0 按已安装的文件、健康、统计和既有
记录核对，OpenAPI 以对应源码与冻结包的字节为准。切换前后的记录数分别
为 142 条设备会话与 109 条审核任务。同一结果由独立读回再次确认。
[去除端点的校验回执](evidence/cutover.summary.json)

设备和审核状态仍使用原有持久目录与配置。发生读回失败时可按已对比的备份
恢复上版冻结源。物理硬件、常驻服务中重跑固件、外部 Pages 发布均未执行。
Burner 提交数为零。
