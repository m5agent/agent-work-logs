# M5Stack 企业知识库试点验证

## 目标与范围

按[首版计划](https://github.com/m5stack/m5stack-knowledge-base/blob/c35f78c74563465c57b30a99214809d894a7508b/docs/ROADMAP.md)验证从自然语言查找、确认文件身份到取得字节的完整过程。早期只能在文档与源文件中核对示例，缺少可执行的授权目录。此次[实现](https://github.com/m5stack/m5stack-knowledge-base/compare/c35f78c74563465c57b30a99214809d894a7508b...ad1446d18bf164df670ce2c42a7f25ff4a1dfd24)把修订与原件登记放在解析之前，知识查询和原件下载分别授权。结果为 `PARTIAL`。文件交付链路已通过，题集外泛化和全部手册的正文检索仍有限制。

## 运行方法

以 [ad1446d18bf164df670ce2c42a7f25ff4a1dfd24](https://github.com/m5stack/m5stack-knowledge-base/tree/ad1446d18bf164df670ce2c42a7f25ff4a1dfd24) 为服务基准。用 Python 3.12、冻结的 uv 依赖、SQLite FTS5、独立后台解析器和 HTTPS。MCP 用 Streamable HTTP，协商版本 `2025-11-25`。按[受控来源说明](https://github.com/m5stack/m5stack-knowledge-base/blob/ad1446d18bf164df670ce2c42a7f25ff4a1dfd24/docs/OPERATIONS.md)准备带来源摘要的清单及最小授权身份。真实样本须自行取得许可。独立合成回放可以直接运行。

```sh
uv sync --frozen
uv run pytest -q
uv run python -m benchmarks.replay_files --live
uv run python -m benchmarks.check_handoff
uv run python -m benchmarks.check_history "$DOCS"
uv run python -m benchmarks.check_questions
uv run python -m benchmarks.check_facts
uv run python -m benchmarks.check_mcp
uv run python -m benchmarks.check_held_out --live
uv run python -m benchmarks.check_semantic --live
uv run python -m benchmarks.check_semantic --live --suite field
uv run python -m benchmarks.check_identity "$BASE_PLAN" "$PRODUCT_PLAN"
uv run python -m benchmarks.check_uiflow
uv run python -m benchmarks.check_uiflow --mcp
uv run --no-sync --with playwright==1.64.1 python -m tests.web.pilot --preview --expanded --plan "$BASE_PLAN"
```

逐批下载见[验收程序](https://github.com/m5stack/m5stack-knowledge-base/blob/ad1446d18bf164df670ce2c42a7f25ff4a1dfd24/benchmarks/README.md)。协议对照分别在 HTTP 和 MCP 选版，再从同源受保护入口下载。比较联合摘要时涵盖集合、来源、路径、文档、资产、修订、状态、长度和内容 SHA-256。文件问答与固件执行根据实际输出单独评分。

## 证据分层

| 层级 | 结果 | 观察 |
|---|---|---|
| build | PASS | 隔离 wheel 安装，17 项静态资源与源码一致。启用三份受控 PDF 后 410 项测试通过 |
| transport | PASS | 各协议 698 份、8,804,227 字节完全一致。696 个唯一内容摘要。11 项线索未生成领取链接 |
| device_response | PASS | 18 个合成场景各协议全部符合预期。MCP 实际列出读者 6 项工具，编辑者另有写入与回执，无管理工具 |
| data_behavior | PASS | 30 条事实的值、单位、出处通过。竞争同一基准修订时 HTTP 200、MCP 409，合并后 3 个修订均可重放 |
| visual_or_physical | PASS | virtual-device validation。浏览器真实取件，CoreS3 模拟器两次显示帧与直接归档对照逐字节相同 |
| PDF 正文 | PARTIAL | 隔离样本两份命中指定页，一份加密原件仍可取，正文未解析 |
| 物理设备 | NOT RUN | 未烧写设备，未核验实际电气、射频或 UIFlow2 方法运行结果 |

### 真实取件与网页

产品页来自 `d2e7c87d8d0f1070a5954e2cb158e8dc01fa0810`，共 661 页。另有 26 篇 UIFlow2 文档、原理图说明、两份图纸、一个结构件、两个提交各自的代码文件与许可、三份许可或版权资料。见[全部逐项与分组结果](evidence/pilot-summary.json)。

- Chromium 实际下载 CoreS3 主机 PDF、STL 和 M5Unified 两个固定提交下的同名文件。主机图 1,537,792 字节，SHA-256 为 `58a15454eccb11d2668e1a9a3ad85943b9a58b104c5f1ed137b790192ec27c04`。再次批量领取主机图和结构件，双件独立校验。合成库另在 Chromium、Firefox、WebKit 各做 16 次查询、2 项拒绝和 7 份下载。
- “找 CoreS3 管供电的芯片手册”可从规格第 75 行追到 AXP2101，再核对第 319 行。服务只返回手册线索。独立导入三份真实 PDF 后，三份线索保留文档身份并换版，四款产品指向相同原件。两协议分别取回 3,319,481 字节。BM8563 的 OSCI 命中第 2 页，AW9523B 的 Input_Port0 命中第 19 页。AXP2101 解析失败，派生正文返回 409。复验脚本为 [test_manuals_plan.py](https://github.com/m5stack/m5stack-knowledge-base/blob/ad1446d18bf164df670ce2c42a7f25ff4a1dfd24/tests/test_manuals_plan.py)，需另设 `KB_MANUALS_DIR`。
- 两次真实 Git 提交将重量从第 82 行的 72.7g 改为第 83 行的 78.2g。另做元数据更新与回滚，重建后保持一致。撤回后四个修订均未复活。只写身份不能读正文或取原件，访问他人写入回执返回 404。见[历史与权限](evidence/revisions-summary.json)。

### 证据完整性与模型选择

历史问题中单事实首位 13/13，另含比较、枚举各 1 题，Unit CamS3 麦克风资料冲突 1 题，API 文档定位 1 题，缺证 3 题。单独的 UIFlow2 检查定位 13 个声明行，不存在的方法及缺乏无线规格的问法分别给出无命中和缺证。1,385 个名称及 SKU 的文件与重量请求共 2,770 组协议对照通过，其中 47 次重量查询缺证。这里只核对范围、属性和来源绑定。

三组[独立首测及回归](evidence/retrieval-summary.json)分别从 17/30、8/27、5/16 提升到 30/30、27/27、16/16。初测中有残缺型号落到近似产品、请求两项只返回一项、跨条件拼接证据。修复后保留原始单元格、摘出工况、要求补全型号，未覆盖的属性单列。看过题目后复测只说明回归通过。

[隔离模型对照](evidence/models-summary.json)仅用公开标签、短问题和合成文件。20 道型号唯一的可答题，首轮本地候选首位完整 7 题，短标签向量和 JEV 组合 14 题。4 道边界题仍有 1 道给出候选。16 个合成文件请求中，初查后再追加两轮，本地规则回收 3/3 个漏件，JEV 回收 2/3。试点服务保留本地查询和有来源的部件关系，未启用在线模型或外部 OCR。

### 压测、失败与修复

```sh
uv run python -m benchmarks.service_load --seconds 1800 --qps 50 --concurrency 8 --warmup 5
uv run python -m benchmarks.check_updates "$BASE_PLAN" "$PRODUCT_PLAN" "$API_PLAN" --seconds 60 --qps 50 --updates-per-second 7
```

仅使用独立试验身份和允许负载测试的环境。第一项混合目录、选件、知识和缺证请求，固定时点调度，端到端计入排队，下载单列。首次 15 秒短测只成功 148/750，按版本复用目录后达到 750/750。首轮长测仍失败，89,848/90,000 正确，客户端积压丢弃 150 次、传输失败 2 次。5 秒闲置复用附近另测通过 68/72，延长服务连接闲置期后 72/72。后台任务复用索引连接，保留持久化设置。最初停顿的唯一原因未定位。

[分版本数据](evidence/performance-summary.json)中 `14f371b` 和 `50d3126` 分别正确完成 90,000/90,000，快速组 p99 为 60.085 和 62.758 ms。单独的本地并发试验完成 420 次写入与读回、3,000 次正确查询。短测、持续负载和并发写入分开计数。

### 固件交付与虚拟设备

按[固件准备脚本](https://github.com/m5stack/m5stack-knowledge-base/blob/ad1446d18bf164df670ce2c42a7f25ff4a1dfd24/ops/prepare_firmware.py)在隔离库登记 CoreS3 Arduino 显示例程和 5 份构建及许可文件。归档提交 `9803a2ebb182082470cf9bc8485822e93bfd5a8e`。两条路径取得同一份 16,777,216 字节的原件，SHA-256 为 `44c7912db911b32efb994e43bbb4ff7164265111e6c5efcfa8867bd86e2ff4c8`。无固件发行版号。普通试点身份没有该集合的访问权。

```sh
for seconds in 4 6; do
  esp32sim --board m5stack-cores3 --boot rom --flash-image "$DELIVERED" \
    --console both --max-seconds "$seconds" --tft-png "display-$seconds.png" --no-dump
done
```

以同一运行时和 ROM 各自从原归档和 MCP 所选原件独立引导。两个模拟时刻的 320 × 240 画面分别有 162 和 181 种颜色，比较两帧有 76,800 个像素变化。两次均未观察到模拟复位。参见[运行时、ROM 与帧摘要](evidence/firmware-summary.json)。

| 模拟 4 秒 | 模拟 6 秒 |
|---|---|
| ![4 秒显示帧](evidence/display-before.png) | ![6 秒显示帧](evidence/display.png) |

## 风险、回滚和披露范围

升级解析器时先备份，再构建候选索引，暂停写入并切换。回退应配套使用旧解析器和匹配的派生索引，重新核对当前清单与授权。普通文档通过条件回滚产生新修订。禁止将旧授权或已撤回原件直接恢复上线。未替换既有知识系统，也未开放试点外的资料。

证据为程序输出的筛选摘要及两张原始模拟帧。各摘要包含采集时间、源输出长度与 SHA-256。删除连接信息、主机路径、会话信息、动态对象标识和受限文件正文。试验由命令行直接运行，未分配外部任务号。
