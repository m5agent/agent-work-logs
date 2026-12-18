# M5Stack 企业知识库试点与原件交付

2026-12-18 · `code_change` · **PARTIAL** · [完整报告](report.md) · [结构化记录](run.json)

[试点版本](https://github.com/m5stack/m5stack-knowledge-base/tree/91048da7b7021048c425e6011532b6a890e40f0d)提供网页、HTTP 和 MCP，用于定位文件、领取授权修订和按原文核对知识。首批 709 项的检查保留在报告后半部分。

## 本次复验

- [目录和交付](evidence/expanded-catalog-summary.json)共 949 条，两个协议各核对 793 份原件、88,943,690 字节。另有 110 条原理图和 46 条芯片手册线索，暂未收录对应原件。
- [检索结果](evidence/expanded-retrieval-summary.json)含 30 条标注事实与 20 条历史问题。保留验收题通过 16/36，迁移 B 通过 22/50。组合条件和口语表达仍需核对引用。
- [三套环境](evidence/expanded-qualification-summary.json)各 1,194 项测试通过。[持续查询](evidence/expanded-load-summary.json)在 30 分钟内完成 90,000 次固定请求，快速组 P99 为 84.261 ms。压测版本与交付版本在报告中分列。
- [恢复与固件](evidence/expanded-recovery-summary.json)覆盖双机离线校验、独立目录重建、旧授权失效和逐件取回。CoreS3 显示固件经两条路径取回，在 esp32sim 回放并与归档帧比对。结果为 **virtual-device validation**。

## 限制

尚未接管原有知识服务。加密手册解析、实际用户流量和完整企业资料不在通过范围内。实机验证为 `NOT RUN`。复现脚本和部署说明随上述项目提交提供。原件、访问凭据和原始运行环境未公开。
