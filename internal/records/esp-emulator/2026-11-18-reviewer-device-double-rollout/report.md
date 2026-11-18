# Device Service 1.96 与 Reviewer 0.26 常驻回读

设备服务固定源码为 `a7dbd9808a09bc507b657995dba079b8075badcf`，OpenAPI 指纹为 `42f18e31af99bde171cd361ca3ecc55504ac0e521e6da71394934ee4502fdce9`。实际隔离功能运行使用 `7e2cca17c5bbae40b6e4380b65e891a7ca9d0454`。两者之间只有状态文档、生成快照和测试清单指纹更新，可执行服务代码和 OpenAPI 字节一致。Reviewer 固定源码为 `a295e0173a0e3157c120de8ba6fcec128aa665c1`，OpenAPI 指纹为 `a2d5daa7ea48e5d446b760f422bfe203963a6a906132cf6f14b44a525784c91f`。

| 服务角色 | 实际切换后回读 |
| --- | --- |
| 工作台 Device Service | 历史 55 条前后一致，目录 36 项、可创建 33 项，接口及文档字节一致，可接受租约。 |
| 审核用 Device Service | 历史 92 条前后一致，目录 36 项、可创建 33 项，接口及文档字节一致，提供 `review-v1`。 |
| Reviewer | 历史 121 条前后一致，运行文件回读一致，worker 就绪，连接到已验收的设备角色。 |

切换验收时两套设备服务均为零活动租约和零活动会话。双服务 SIGKILL 固件回归在隔离 Linux 虚拟机执行；本记录覆盖常驻版本、历史与接口验证。Burner 未提交。[有界操作回执](evidence/resident-double-recovery.summary.json)
