# m5doc_mcp 检索结果中的产品型号、SKU 与来源异常

**后续复测**　[上游更新后的独立复测](report.md#上游更新后的独立复测) 使用已有 JEV 排序、分页和中英文提示的 `8af2853` 基线。词法首位命中由 4/6 提升到 6/6。当前候选请使用 [0002 补丁](patches/0002-preserve-ranking-and-source-status.patch) 与 [新版回放](code/replay_ranked.py)。[独立结果汇总](evidence/ranked-replay-summary.json) 保留新基线及候选的各项结果。

## 初次复现与旧基线

2026-12-26 UTC · `code_change` · **PASS（合成场景）** · 自主回归，无关联工单

针对 [m5doc_mcp 的固定基线](https://github.com/yuyun2000/m5doc_mcp/tree/4889e0d286ef637eb6541773e1cf18c3b55599c8) 检查 `knowledge_search` 返回给客户端的参考片段。6 个刻意把目标型号放到后面的样例中，目标片段排首位的个数从 0 增至 6。8 个比较、未知型号与泛问样例均保持原序。两版各调用工具 19 次，各发出 20 次检索请求。

## 关键证据

- **hardware validation** 仅覆盖 macOS arm64 实机上的 Python 服务和 HTTP 回环。Uvicorn 运行原仓库的应用，合成上游在另一条线程提供固定片段。没有接入开发板或远程检索服务。
- 基线 25 项单测、候选版 32 项单测全部通过。另做的 4 个异常与空结果检查分别验证无命中提示、工具错误状态及双来源中一个失败时的提示。
- [补丁](patches/0001-prioritize-product-matches.patch) 对固定基线通过 `git apply --check`，应用后 5 个改动文件与候选提交 `9c25d80cd94103494fda1103f3a5ac012976c4ef` 的内容逐一相符。未部署。

## 文件

[方法、结论和局限](report.md) · [运行清单](run.json) · [协议观测汇总](evidence/replay-summary.json) · [回放程序](code/replay.py) · [依赖版本](code/requirements.txt)

## 未覆盖项

真实上游的召回率、业务问答准确率及网络延迟均为 **NOT RUN**。合成上游预置了正确片段，结论仅适用于收到这些片段后的处理。
