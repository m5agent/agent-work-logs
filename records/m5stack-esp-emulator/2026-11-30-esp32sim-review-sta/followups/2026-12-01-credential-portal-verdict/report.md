# #238 FlipHack 门户判定与回归

原版 FlipHack 0.1.0 的 STA 回执为 `NOT_USED`，总判定曾为 `E_NETWORK_PARTIAL`。原版镜像与源代码交叉核对表明，唯一的网络功能是收集登录凭据的 SoftAP 门户。改动只认经字节校验的镜像 SHA-256 `16fef3c3d7463d02c8db7d5f1b74f6be95b227a18952c1c071b646645a56e7d0`。自动及显式提交沿用外部依赖的禁止规则。其他镜像继续按同来宾 STA 证据判定，文案提及门户不会触发该规则。 [原版虚拟设备证据](https://github.com/m5agent/agent-work-logs/blob/a2acdda1fdd43dc601add201daae32bc7f43e55e/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-application-network-boundaries/report.md)

| 验证 | 结果与范围 |
|---|---|
| Python 3.9 和 3.12 单元测试 | 各 597 项通过。覆盖真实 STA 数据面不完整仍为 `E_NETWORK_PARTIAL`、描述同时声明 STA 与门户、错误声明哈希、非通过及提交保护 |
| FlipHack 原版 staged / 线上 shadow 复判 | `EXTERNAL_DEPENDENCY / credential_collection_portal`，STA / 数据面均为 `NOT_USED`，凭据收集已在回执标记 |
| FlipHack 门户与提交 | 门户 `NOT RUN`，未创建来宾、未发送输入、无提交事件或文件 |
| 现有 STA 正向对照 | 相同保存镜像在 staged esp32sim 上，STA、数据面与抓包隔离均 PASS。整项固件审查保留独立的交互覆盖限制 |

最初的 Python 3.12 staged STA 对照在连接来宾前遇到响应流 `EBADF`。切换到与驻留审查相同的 Python 3.9 后，网络对照和两份 staged 结果通过预定验收。该响应流问题超出本次改动，仍保留原始失败记录。线上审查维持 shadow 且提交禁用，变更前已备份代码、配置与数据库并为审查代码准备回滚。配置读回一致，历史源任务及镜像未变。

META TV IR 未启动新的主动回放。原版已有扫描证据，但没有同来宾关联、DHCP 租约或数据面证据，STA 仍为 `PARTIAL`。电视和红外功能为 `EXTERNAL_DEPENDENCY / tv_ir_peer`。没有新增该原版的抓包。此前逐板四组对照与隔离审计的结论保持独立。 [原版证据](https://github.com/m5agent/agent-work-logs/blob/a2acdda1fdd43dc601add201daae32bc7f43e55e/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-application-network-boundaries/report.md) · [逐板及隔离验收](https://github.com/m5agent/agent-work-logs/blob/3cf99c95f600ebe2e842107c8e39a759a8345047/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-board-controls/report.md)

证据摘要保留镜像、回执和正向对照抓包的 SHA-256，移除了任务和来宾标识、网络地址与局部部署配置。驻留部署及回滚记录另存于内部归档。
