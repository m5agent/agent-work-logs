# Tab5 ISP 第二轮独立复核

场景为 Tab5 原生虚拟设备的 ISP、CSI → DW-GDMA → 原版 Camera 预览及伴随回归。
8 个会话全部通过，AF 锐化输出和其它统计模式继续保留在模型缺口登记中。

- [完整报告](report.md)
- [结构化执行记录](run.json)
- [会话证据摘要](evidence/session-summary.json)
- [独立统计和预览参考](evidence/reference-summary.json)
- [成对 Hello 对照](evidence/hello-summary.json)
- [独立参考程序](code/independent-reference.py)

运行时和平台改动由对应 PR 提交交付。原始会话包含私有会话明细，公开摘要保留输入与证据摘要和必要行为字段。
实体相机、浏览器 Camera 来宾、滤波 AF、JPEG 和长时采集为 NOT RUN。
