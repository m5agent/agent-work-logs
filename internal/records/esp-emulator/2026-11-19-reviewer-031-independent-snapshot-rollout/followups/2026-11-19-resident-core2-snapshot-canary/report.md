# Core2 单项常驻路由和首次快照验证

在 Reviewer 0.31.0 代码更新及隔离同路径资格验证之后，本轮受控配置常驻 Core2 单项路由。最终回读主后端与可选 Linux 后端均 ready，准入仅为 `core2_2048`，其他类型没有开放。角色配置、主机地址和认证材料仅在私有事务中保留。

首次生产合规保存快照请求只发送一次，`202 / queued=1` 创建独立任务。标准审核 `done / SIM_VERIFIED`；独立严格验收保留 `PARTIAL`：初始棋盘已经靠右，第一步右移 `NOT RUN / no_legal_move`，七次实际合法移动覆盖四个方向。没有重放或追加任务补足八次。详见[公开功能记录](../../../../../../records/esp-emulator/2026-11-18-linux-durable-reviewer-pilot/followups/2026-11-19-reviewer-linux-snapshot-routing/followups/2026-11-19-installed-linux-worker-component/followups/2026-11-19-independent-saved-snapshot-clone/followups/2026-11-19-resident-core2-snapshot-canary/report.md)。

独立只读审计对备份逐行比对旧 131 个审核、159 个批次、2,453 个事件；重新核对旧 2,818 个证据文件、208,742,713 字节，均与基线相同。父记录的 377 个文件、126 条事件、SQL 行及 API 快照保留，旧版本槽未改变。计数是本次基线和观察窗口，不用于声明全局总量永久固定。

worker 与卷绑定在配置前后相同，保留一个新的停止会话，工作 Flash 释放，本次结束时活动租约与创建意图为零，没有在主后端新增会话。后续认证导出七个稳定载荷摘要相同，ZIP 容器摘要可以不同。

后续若撤销单项准入，应先停止新准入并等任务、租约及创建意图清空；保留已生成的任务、关系和证据，不可回滚数据库覆盖新增记录。物理 Core2 本轮未执行，没有启用其他板卡或提交 Burner。
