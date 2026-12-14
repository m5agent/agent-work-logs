# DogWalk 首次散步、手表记录与备份恢复

- 日期 2026-12-14
- 结果 `PARTIAL`
- 工作类型 `code_change`
- 来源 [首轮验证中的三个可重复问题](https://github.com/m5agent/agent-work-logs/blob/f4706527459a60a363fe70bab7e32e7fbe0098c9/records/dogwalk/2026-12-14-macos-data-roundtrip/report.md)
- 源码 [上游 1bff1bc](https://github.com/yuyun2000/dogwalk/tree/1bff1bca3f4e77441b2409fdb9dda0945d0f55b6)，修复 [m5agent/dogwalk @ 3e84883](https://github.com/m5agent/dogwalk/commit/3e8488391a54e0793ca85906f4319cc337d38bc3)
- 环境 Apple Silicon Mac、macOS 26.5.1、Swift 6.3.3、Python 3.13.15

## 结论

第一次开始散步可以留空名字，随手记能撤销。删除 A 后 B 的摘要仍为一次散步和一次排便。手表未选择反应的三次记录都待确认。原先遭拒的 101.34 MiB 文件现可恢复，138.67 MiB 样本分卷还原后照片逐字节相同。

## 关键证据

- 构建和运行见 [Swift 测试](evidence/swift.log)、[Python 测试](evidence/python.log)和[端到端合成样本](evidence/roundtrip.log)。
- 产物为可审查的[源码提交](https://github.com/m5agent/dogwalk/commit/3e8488391a54e0793ca85906f4319cc337d38bc3)，无固件、生产部署或商店发布。
- hardware validation 覆盖 Mac 上的原生 SwiftUI 局部视图、文件读写和本地 MCP 会话。virtual-device validation 覆盖 iPhone 首屏和 Watch 演示界面。
- [报告](report.md)、[运行清单与文件哈希](run.json)、[复现入口](code/run.sh)及[证据目录](evidence/)可交叉复核。补丁以公开源码提交交付，未复制上游代码库。

## 未覆盖项

手机与手表实际配对、户外定位、系统健康读写、跨设备私有同步和手机大包内存峰值为 NOT RUN。验证使用测试数据。
