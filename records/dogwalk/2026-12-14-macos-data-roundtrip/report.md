# DogWalk 记录归属、备份往返与本地 Agent 验证

## 背景与结论

为核对[项目里程碑](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/docs/DESIGN.md#L271-L279)，在实体 Mac 上验证伴随工具和共享实现。整体 PARTIAL。常规样本往返及 MCP 查询可用，备份体积、档案归属与默认反应有可重复的边界结果。没有修改应用、提交商店或调用外部模型。

## 执行

从 2026-12-14T17:27:35+08:00 到 2026-12-14T17:27:39+08:00，macOS 26.5.1 arm64，Apple Swift 6.3.3，Python 3.13.15。在空工作目录将本记录的 code 目录放到 dogwalk 检出目录旁，使用带 Swift Testing 框架的 Apple Command Line Tools。

```sh
git clone https://github.com/yuyun2000/dogwalk.git dogwalk
git -C dogwalk checkout --detach 1bff1bca3f4e77441b2409fdb9dda0945d0f55b6
bash code/test-core.sh dogwalk
(cd dogwalk/tools/dogwalk-mcp && python3 -m unittest -v test_dogwalk_mcp.py)
bash code/verify.sh dogwalk
python3 code/assets.py dogwalk
```

首次直接运行 Swift 测试缺少 Testing 搜索路径，脚本补入开发工具附带的框架及运行库。工具链缺少 SwiftData 编译宏，场景程序以 [Memory.swift](code/Memory.swift) 代替数据库增删查和保存。它链接原包并直接编译 [TransferImportExportService](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalk/Services/TransferImportExportService.swift) 与 [AgentExportService](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalk/Services/AgentExportService.swift)。模型去掉持久化标注与图片缩放器，偏好设置使用独立域。抽取的视图逻辑只执行数据计算。脚本限定提交，避免行号随代码移动。测试数据全部合成。

## 结果与依据

| 层级 | 状态 | 观察 |
| --- | --- | --- |
| build | PASS | 构建了 Mac 的共享包和验证程序，Swift 15 项和 Python 6 项均通过。 |
| transport | PASS | [标准输入输出客户端](code/client.py)与原 Python 服务完成初始化、工具枚举、调用与重启重读，枚举到 11 个工具。 |
| device_response | PASS | 文件夹含两只狗、两次各 600 秒和 500 米的记录。7 日统计合计 20 分钟、1 公里、2 次排便，重启后按 ID 读取单次 600 秒和 1 次排便。界面草案进入 inbox。 |
| data_behavior | PASS | 小备份首次新增两次，两个事件和两个媒体载荷均保留。重复导入新增零次。 |
| data_behavior | FAIL | 每条散步放入 74 或 76 个 512 KiB 合成块。两条合计 74 MiB 时归档 98.67 MiB 可解析，76 MiB 时归档 101.34 MiB 被同版解析器拒绝，DogWalkImport 2。[导入上限和写出逻辑](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalk/Services/TransferImportExportService.swift#L24-L89)的限制不对称。 |
| data_behavior | FAIL | 两犬各一次散步和一次排便。[删除 A](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalk/Views/Dogs/DogsHubView.swift#L609-L633)后，[B 的 14 天摘要筛选](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalk/Views/Dogs/VetSummarySheet.swift#L25-L54)从 1 / 1 变成 2 / 2。删除将 A 的记录置为无归属，单犬查询又接纳无归属项。 |
| data_behavior | PARTIAL | 抽取[事件构造](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalkWatch/WatchWorkoutManager.swift#L275-L304)并置定位为空，三次快捷记录同一项目均未指定反应。导入后 [正向计数](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/DogWalk/Views/Dogs/SocializationView.swift#L72-L81)为 3，三次均为平静。未在手表点击。 |
| data_behavior | REVIEW | 未设家且显式启用测试目录，合成的 healthkit 来源记录写出零轨迹点，保留合成的平均心率值 99 和训练标识字段。仅观察本地文件，未读真实健康数据，也未测试云端。 |
| visual_or_physical | NOT RUN | 素材清单 15 项哈希及 PNG 尺寸通过，仅为文件核对。未进行手机、手表或其模拟器验收。 |

实际输出在[场景日志](evidence/check-final.log)，源样本在[场景程序](code/Scenarios.swift)。未保存用户数据、路径或设备标识。原始输出大小和 SHA-256 见[运行清单](run.json)。

## 风险、复测与回滚

建议以分卷备份及恢复后的媒体校验解决体积不对称，用归档身份区分历史记录与初始无归属记录。未确认的反应可留待用户补充。复测需用隔离的 iPhone、Watch 测试资料重复上述场景，并加入卸载恢复与断线重连。Mac 验证不覆盖 SwiftData 持久化、设备通信、定位精度、HealthKit 授权或 CloudKit。无设备或线上数据变更，复现者可清理自己的临时测试目录。
