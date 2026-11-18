# Device Service 1.95 与 Reviewer 0.25 常驻切换

切换后以同样的验收项重新回读两套 Device Service 和 Reviewer。两套设备服务使用源提交 `5b4b664272cab0a419257327baf42b26b12d79f6`，OpenAPI 版本 1.95.0、SHA-256 `900f9734795148a0fc28dc5ff494177041933db88d9b01a79e4484fee002736f`。Reviewer 源提交 `0f732ea5c62596c0137e8ca0cd3a32e7aa3c3988`，OpenAPI 版本 0.25.0、SHA-256 `8894feba45bd97070953689170ce3d8700d1e177b94ff9b40f5a222884b1583c`。

| 角色 | 切换验收 |
| --- | --- |
| 工作台 Device Service | 55 条既有会话历史完全一致，目录 36 项、33 项可创建，接口文档字节一致，验收时零活跃租约及会话。 |
| 审核用 Device Service | 92 条既有会话历史完全一致，目录 36 项、33 项可创建，接口文档字节一致，验收时零活跃租约及会话。 |
| Reviewer | 118 条既有任务历史完全一致，安装文件回读相同，审核进程就绪且绑定协调切换后的设备角色。 |

设备服务宣布创建恢复能力 `review-v1`。切换验收为 PASS，Burner 未提交。这里记录版本、接口和历史；实际重启边界使用隔离 macOS Core2 原版和 ARM64 Linux Cardputer ADV STA 的独立复验。[有界回执](evidence/resident-create-recovery.summary.json)
