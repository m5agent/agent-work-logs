# Reviewer 0.31 代码更新与历史保留

本轮在隔离安装中先完成原版 Core2 的独立快照克隆验证，再受控将 Reviewer 从 0.30.0 更新到 0.31.0，精确源码 `1151dda034d6ec43dcd8c5ef895ae79e009d088f`。现场最终只读回读为 `LIVE_VERIFIED`，配套 Device Service 仍固定为 1.99.3。

受控更新前建立在线数据库备份。独立复核备份完整性、131 个审核、159 个批次、2,453 个事件的有序行摘要与最终回读相同；旧表结构摘要不变。更新仅新增快照关系，最终关系为空，创建意图与活动租约均为零。旧归档两端摘要与现场基线一致，配置、启动配置及配套设备身份保留由现场事务校验。

常驻主后端 ready，可选 Linux 仍为 `503 / not_configured`；没有启用生产 Linux 路由，也没有创建生产克隆任务。326 项本地测试通过；[公开功能记录](../../../../records/esp-emulator/2026-11-18-linux-durable-reviewer-pilot/followups/2026-11-19-reviewer-linux-snapshot-routing/followups/2026-11-19-installed-linux-worker-component/followups/2026-11-19-independent-saved-snapshot-clone/report.md)对应隔离实例的原版运行、幂等响应、父记录保留和正常停止。运维回读没有被当成生产应用验收。

若后续需要回退，须先确认新增关系仍为空、任务与创建意图均空闲，再沿已保留事务执行受控恢复；不得覆盖新产生的记录。认证、配置值、地址、端口、主机路径和唯一标识留在私有事务，不随此摘要发布。未提交 Burner。
