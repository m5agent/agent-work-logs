# M5Stack 企业知识库 3.6.0 的规范检索与手册复用验证

2026-12-22 UTC · `code_change` · **PARTIAL**

[3.6.0 源码](https://github.com/m5stack/m5stack-knowledge-base/tree/32f0dbd7212ed91fb69c68873b6e700f4374d57c) 支持按审核状态、适用范围和测试项查询原文。84 页里的 254 个测试项各定位一次，逐条回读都与对应段落一致。独立题组中，69 道有明确答案的题有 62 道首条命中，69 道都在前五条找到依据。

5 份有原件的手册中，4 份新增，1 份通过既有记录引用。另有 24 条只提供待补信息，1 条型号不符。仅凭文件名或型号找到的候选保持独立，不能据此确认版本。

**virtual-device validation** · 使用经授权读取的 CoreS3 固件完成 ROM 启动。两张画面与对照一致。实板 **NOT RUN**。

[方法、偏差和复测步骤](report.md) · [运行清单](run.json) · [测试项和文件](evidence/handbook-summary.json) · [查询](evidence/reader-summary.json) · [固件](evidence/devices-summary.json) · [构建](evidence/build-summary.json)
