# DogWalk 记录归属、备份往返与本地 Agent 验证

- 日期 2026-12-14
- 结果 `PARTIAL`
- 工作类型 `report`
- 来源 [DogWalk 的数据恢复与 Agent 验收设计](https://github.com/yuyun2000/dogwalk/blob/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6/docs/DESIGN.md#L271-L279)
- 源码 [yuyun2000/dogwalk @ 1bff1bc](https://github.com/yuyun2000/dogwalk/tree/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6)
- 环境 Apple Silicon Mac，macOS 26.5.1，Swift 6.3.3，Python 3.13.15

## 结论

Mac 本地 Agent 读取了 Swift 写出的两条合成记录，返回 20 分钟、1 公里、两次排便，重启后仍可读取单次详情。相同备份服务写出的 101.34 MiB 文件被其导入入口拒绝。两只狗各有一条记录，删除其中一只后，另一只的摘要过滤结果从一条变为两条。

## 关键证据

- 构建与测试见 [Swift 测试](evidence/swift-final.log)和 [Python 测试](evidence/python-final.log)。
- 产物为临时备份与合成数据目录，无部署或固件。
- hardware validation 仅覆盖 Mac 本机文件和 MCP 标准输入输出链路。应用逻辑用内存集合代替 SwiftData 查询，详见[结果日志](evidence/check-final.log)。
- [报告](report.md)和[运行清单](run.json)记录复测方法和哈希。[复现脚本](code/verify.sh)只在临时目录准备测试，没有上游修改或补丁。

## 未覆盖项

iOS / watchOS 界面、配对通信、真实 HealthKit 读写、SwiftData 持久化和云端同步均为 NOT RUN。此记录只归档可以在 Mac 执行和复核的行为。
