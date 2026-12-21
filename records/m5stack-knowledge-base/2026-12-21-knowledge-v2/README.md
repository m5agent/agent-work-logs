# M5Stack 企业知识库 v2 公开资料检索与只读接入

- 日期为 2026-12-21 UTC，类型为 `code_change`，整体结论为 **PARTIAL**。
- 目标是让获准的读者无需登录就能检索、回读和取件，管理员独立签发身份，同时让使用者能核对模型选出的依据。来源为[项目 v2 试点](https://github.com/m5stack/m5stack-knowledge-base/blob/32d8b097212dd0ceeaf8711bf28f9723ca9cc915/docs/PILOT.md)，未关联独立议题。
- 服务源码为 [m5stack/m5stack-knowledge-base @ 32d8b09](https://github.com/m5stack/m5stack-knowledge-base/tree/32d8b097212dd0ceeaf8711bf28f9723ca9cc915)。测试使用 Linux 服务、Python 3.11 至 3.14、HTTPS、浏览器、MCP 及 CoreS3 虚拟设备。

## 结论

开放读取、受限写入、管理操作、查找原件及隔离恢复均已实测。标题向量和 JEV 在 295 道固定题上的通过数从仅本地 183 增至自动模式 247。同时问两项规格时，知道印刷字段名与使用自由问法的表现有明显差异，仍须核对原文。看图检索适合列候选，未接入线上索引。

## 关键证据

- 服务代码在四个 Python 版本分别通过 1,743 项测试。[构建与回归](evidence/regression-summary.json)包含修复前失败和复测。
- [访问与浏览器](evidence/release-users-summary.json)记录两种 MCP 连接方式、读者与管理员切换、临时密钥生命周期、受限操作与取件。
- [原件与恢复](evidence/release-originals-summary.json)比对 949 条记录。各协议可下载 793 份，另有 156 条只提供来源。
- [检索与回读](evidence/release-retrieval-summary.json)、[原表双问题](evidence/field-checks-summary.json)、[压力测试](evidence/load-summary.json)及[离线媒体实验](evidence/media-summary.json)展示不同口径的结果。
- [虚拟设备验证](evidence/virtual-device-summary.json)使用领取的同一份 CoreS3 固件，两次 ROM 启动后的帧摘要均符合基准。

## 文件和边界

[完整报告](report.md)说明方法、原始问题、失败原因、风险和回退。[结构化记录](run.json)列出各层结论。[证据](evidence/)均为带时间和摘要的脱敏汇总。修复直接纳入源仓库，重建和测试程序均可通过固定提交取得，故不另附补丁或工程副本。

独立中英文双规格题严格通过 6/28，资料缺失时仍可能误报。未验证公司网络之外的使用场景、真实工位拍照、自然语音或实体硬件特性。
