# M5Stack 企业知识库 3.9.1 的产品附件检索

2026-12-22 UTC · `code_change` · **PARTIAL**

输入型号、板件和文件格式后，可以在同一次检索中拿到原件、对应的产品页和引用行。[3.9.0](https://github.com/m5stack/m5stack-knowledge-base/tree/098cb0754fb5165cd41ee6005258d63e851b91c0) 加入图片、结构目录和文件约束的核对。[3.9.1](https://github.com/m5stack/m5stack-knowledge-base/tree/7f43b3f2ffd03fe35f5a24ced83867961d5a5efc) 补上完整产品名加 `.stl` 的写法。问题来自服务验收，没有关联的公开工单。

**最重要的区别是能下载与能确认用途。** 两批问题要求取回 31 和 50 个指定原件。3.9.0 都将对应文件排在首位，下载摘要也全部匹配。按无需进一步复核的严格标准，分别只通过 27 和 43 个。评价用的问题在首次测量后参与了调试，结果仅代表这批回归题。

| 核对范围 | 结果 |
| --- | --- |
| 构建与交付 | Linux 上的 Python 服务和 SQLite FTS5，HTTPS、MCP 与只读客户端。两个版本均在 Python 3.11 至 3.14 和三套浏览器引擎上测试 |
| 限定文件 | 针对 5,363 组构造问题核对两种接口，其中 4,205 组反例均未误发。早期版本曾误发，单独保留结果 |
| 文件名修复 | 在 110 个型号上重放 990 组问题，含 550 组拒绝用例。核对文件行、结构目录、原件和许可 |
| 设备证据 | **virtual-device validation** 搜索得到的 CoreS3 镜像在虚拟设备上从 ROM 启动，两帧画面与基准一致。实物验证 **NOT RUN** |
| 性能 | 单独检索的 9,000 次主请求全部正确，快速组 P99 为 142.6 毫秒。混合检索的 9,000 次主请求也都正确，P99 为 220.1 毫秒，原文回读完成 2,880 次，最低要求 2,916 次 |

[完整报告](report.md) · [运行清单](run.json) · [源码差异](https://github.com/m5stack/m5stack-knowledge-base/compare/642e0e4caf3dbb17395d0501048cfffcceeec349...7f43b3f2ffd03fe35f5a24ced83867961d5a5efc) · [首次失败与修复](evidence/filenames-summary.json) · [设备与协议](evidence/build-patch-summary.json) · [负载](evidence/load-summary.json)

代码与测试在上述源码仓库维护。没有单独的补丁或重复的测试工程。记录只放脱敏摘要，原始问题、受控文件和镜像没有随记录公开。
