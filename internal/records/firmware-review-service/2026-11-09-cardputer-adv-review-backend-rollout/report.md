# 本地固件审核运行时切换报告

目标是把固件审核流量切换到使用 Cardputer ADV 修复版原生 QEMU 的独立 Device Service，并保留原版 MP3 固件的 dry-run。主线交付、服务健康和固件功能是三个独立验收面。

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| 运行时身份 | PASS | Device Service 源码为 `340d80cf2e54bbe867f5dbade422ac0907251607`，审核运行中的 QEMU SHA-256 为 `d150c645291e66202d73eb6bdc98900980c2dcb4e851b41d9386dfa6a1ae4b7d` |
| 审核服务路由 | PASS | 切换后健康，能创建 Cardputer ADV 审核会话。审核服务源码 `b974d266a53833b17a23f615f1a53cd4ee91c7bf` 在常驻 Python 3.9 环境通过 35/35 项测试 |
| Device Service | PASS | 移除临时 SPI trace 后重启独立服务，健康且 Cardputer ADV 可创建。停止会话仍保留帧与设备状态 |
| dry-run 审核与留证 | PASS | 同哈希保存快照审核为 `done / SIM_VERIFIED`，回车后出现已知曲目扇区、播放帧和匹配 PCM。可写 Flash 已释放，来宾进程已退出，原始无帧尝试保留在审核历史 |
| Burner 提交 | NOT RUN | 审核报告为 `NOT SUBMITTED`，重启后提交开关仍关闭 |

回滚边界为本次更新的审核路由和所选运行时。回滚需要先核对活动审核与会话，恢复上一份路由配置和运行时，随后回读健康及历史。只有实际执行时才登记回滚结果。

本记录只写技术事实和哈希，内部端点、凭据、服务状态路径以及任务与设备唯一标识保留在本地原始记录。
