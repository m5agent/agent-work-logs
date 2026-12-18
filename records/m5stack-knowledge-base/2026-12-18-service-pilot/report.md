# M5Stack 企业知识库试点验证

## 2026-12-18 扩容复验

本节更新下方 709 项基线。现有 949 项资料，两个协议各完成 793 份原件取件。保留题的证据完整性仍不足，整体结论为 **PARTIAL**。固件执行为 **virtual-device validation**。

### 如何重复检查

交付版本为 [91048da](https://github.com/m5stack/m5stack-knowledge-base/tree/91048da7b7021048c425e6011532b6a890e40f0d)。复现实验采用 [93e7e09d671f495adaf48bc7dd36847ddc1f89c3](https://github.com/m5stack/m5stack-knowledge-base/tree/93e7e09d671f495adaf48bc7dd36847ddc1f89c3) 的程序和冻结依赖。按[样本说明](https://github.com/m5stack/m5stack-knowledge-base/blob/93e7e09d671f495adaf48bc7dd36847ddc1f89c3/docs/OPERATIONS.md)准备受控的源提交、文件与各自的许可。用[验收命令](https://github.com/m5stack/m5stack-knowledge-base/blob/93e7e09d671f495adaf48bc7dd36847ddc1f89c3/benchmarks/README.md)分别完成原件、产品页、UIFlow2、图纸线索、两组手册线索、结构和扩展件八批对照。服务指标按版本分列。

- **安装与环境**　最初从独立目录运行时，有五项真实来源测试只认相邻仓库，实际被跳过。改为显式传入各仓库，五项均执行通过。修正 Python 3.13 触发的正则参数弃用警告后，将这类警告当作错误。从独立 Git 归档运行 Python 3.11.16、3.12.14 和 3.13.15，SQLite 3.53.1，各 1,194 项通过，零跳过。详见[三套环境与浏览器记录](evidence/expanded-qualification-summary.json)。
- **原件交付**　[对照结果](evidence/expanded-catalog-summary.json)包括 661 个中文产品页、26 份 UIFlow2 文档、1 份原理图说明、主机和底座 PDF 两份、94 份设计、两个固定代码提交的四份文件与五份其他许可和署名。每个协议从受保护的原件接口读取 88,943,690 字节，按不可变内容去重为 791 个对象共 88,941,564 字节。MCP 用于查找和确认修订，字节由同源 HTTP 传输。18 个合成文件案例两端各通过 18 个。
- **来源线索**　另有 110 条原理图线索、46 条手册线索。手册涉及 68 款产品的 83 处引用，含 14 份共用资料。按产品、SKU、料号和版次查找，核对各条原文引用。156 项只有线索，直接请求原件均返回 410。共用手册 OV3660 的 U082、U082-F、U082-X 分别定位到第 121、134、141 行。
- **设计文件与交互**　[浏览器和命令行](evidence/expanded-interfaces-summary.json)验证 92 个 STL 共 1,386,160 个三角面。Chromium 以 320、1440 像素宽度各逐件读取、校验并预览 69,315,728 字节。另从两种协议各执行 29 条模板和封装操作，11 个错误范围没有拿到文件。K128 的 PCB 文件是扩展模块模板，S012 为独立的 SMD 封装。核对许可和署名文件，未验证实体适配、板级工程或制造。首次并发复测共用身份曾触发 429。将限流单列后按各自授权复测，结束后撤销临时身份。
- **空库与升级库**　空库 9 个导入计划形成 949 个修订，重复导入均无变化。升级库有 950 个修订，其中 CoreS3 模型修订 2 补齐来源与许可，字节与初版一致。按来源提交、集合、路径、状态和字节对照，两库 949 项一致。独立建库的标识不同，不能用于证明备份恢复成功。

### 知识检索的边界

[查询样本和统计](evidence/expanded-retrieval-summary.json)来自 [cc5152bdbe589d843773bef7119a84b3fdff0358](https://github.com/m5stack/m5stack-knowledge-base/tree/cc5152bdbe589d843773bef7119a84b3fdff0358)。HTTP 与 MCP 用同一问题和范围，不将答案作为输入。30 条标注事实通过。历史 20 个问题的预期行为均匹配，其中 13 项是直接单事实首位命中，其余是比较、枚举、冲突、仅文档与 3 项缺证。UIFlow2 两协议各通过 15 项声明定位或边界检查，未执行设备 API。

| 组别 | 首次通过 | 本次通过 | 本次可答题的首位完整 / 前十完整 |
|---|---:|---:|---|
| 口语和字段回归 | 8/27、5/16 | 27/27、16/16 | 22/22、13/13 均首位完整 |
| 另 24 道新产品题，已用于回归 | 8/24 | 24/24 | 18/18、18/18 |
| 独立验收，保留题 | 12/36 | 16/36 | 12/28、14/28 |
| 迁移 A，已用于开发 | 21/50 | 34/50 | 26/40、29/40 |
| 迁移 B，保留题 | 18/50 | 22/50 | 19/40、22/40 |

通过数包含正确澄清和明确缺证，首位完整还可含待复核的原文。首轮是各题组冻结时的结果。保留题只看汇总，但多次比较过版本。早期对照在验收组通过 20/36，高于本次 16/36。与上一版本相比，本次验收组前十完整还少 1 项。新版本在迁移两组前十未检出错型号，但未完全解决多工况、组合属性和近义表达。允许另查同型号原文后，验收组前十来源覆盖可达 22/28，迁移两组合计 68/80，其中分别仅 10/28 和 40/80 得到确认。人工核对线索不能当作答案。

[按固定产品页核对字段](evidence/expanded-fields-summary.json)。型号与 SKU 形成的 2,770 个对照通过。重量、毛重、产品尺寸和包装尺寸共 2,580 条记录通过。由 1,466 种原文标签生成的问题中，首位精确命中 7,402/7,469。其余 37 项需澄清、8 项冲突、17 项缺证、5 项只有段落。首轮 35 个无依据的数量问题均未按要求留空，修正后全部留空并保留 20 个有效数量。连接器另测两个接口各 16 个有效标签和 49 个反例。

从 36 页的 42 处功耗读数独立生成 163 个问题。首测没有一条同时满足状态、量值、单位和原文位置，中间版本 140 条，修正后 163 条。336 个不匹配条件中，严格留空从 334 提升至 336。命令行原本漏掉了所选属性标志，修复后通过 HTTP 与 MCP 均能用 Module ASR 第 53 行表头、第 63 行原文核对 5 V 待机 52.14 mA。未从瓦数推算。由原表生成的问题不能估计自然提问的正确率。

### 更新、故障与回放

[维护记录](evidence/expanded-maintenance-summary.json)按 10 个真实历史提交复跑同步，三次周快照分别收录 656、658、661 页。每协议核对 2,084 个发布项共 15,932,955 字节，另回读旧版本 150 次。公开范围缩减的两条变更被拦截，先前的 617 页继续保留。初次发现某个未改动原件缺失，版本指针仍能前移。修复后预览和发布均要求原件可校验。未修复的故障也会阻止冷备创建与复核。解析器从 local-2 切换到 local-3 时保留上一个索引，切换和检查耗时 4.033 秒。

三份合成 Git 提交做 10 次导入、每协议各 38 次查询、合计 38 次下载和 4 次版次切换审计。旧计划不能无提示地替换当前提交，显式回切需要匹配原有版本。该检查覆盖已登记的路径。

过期失败作业重试曾使新版本的正文转为待解析。初测 12 次均出现读取 409 和零命中。修正后 6 次隐藏过期操作，另 6 次只拒绝已失效的重试，新版仍能读取。另 6 个正常重试均通过。6 个同时重试请求只有一次获准，16 次发布竞争后新修订仍可用。

[并发复测](evidence/expanded-concurrency-summary.json)使用 949 项资料的本机隔离库。60 秒内 3,000 次查询全部正确，420 个私有进度修订逐一读回，未获授权的读取返回 403。不将本机耗时作为目标服务性能。

### 持续查询和下载

[扩容压测](evidence/expanded-load-summary.json)在 [bd13b83](https://github.com/m5stack/m5stack-knowledge-base/tree/bd13b837b6b517835208ab78066a9313746f6775) 上运行，开启分段计时。预热 5 秒后以 8 个并发槽、每秒 50 次的目标持续 1,800 秒。HTTP 和 MCP 各 45,000 次，合计 90,000 次符合预期。没有丢弃、降级或错件。含排队耗时的中位数为 14.717 ms，P95 为 40.135 ms，P99 为 87.398 ms，最大 158.77 ms。快速组 P99 为 84.261 ms。八类固定查询不包含下载、在线模型和真实用户流量。

[交付版本](https://github.com/m5stack/m5stack-knowledge-base/tree/91048da7b7021048c425e6011532b6a890e40f0d) 关闭分段计时，代码与 93e7e09 一致。该版与长测版本的服务代码仅调整正则表达式调用参数的写法。原件按批串行核对。HTTP 选件后首块 P95 为 7.71 ms，MCP 选件后为 7.81 ms。按各 793 次取件的顺序统计量计算。两条路径都通过同源 HTTP 传输，首块计时从下载请求开始。完整操作包含查找、读取对照样本、取件和校验，P95 分别为 19.29 ms 和 24.01 ms。

### 恢复与可执行验证

[离线故障试验](evidence/expanded-cold-summary.json)中，校验值错误、等长单比特篡改后的校验与恢复、缺少当前权限清单、误用另一库清单，五项均被拒绝。原始副本未变。

[交付复核](evidence/expanded-recovery-summary.json)先在两个环境离线校验同一份服务备份，再在独立目录用当前授权恢复，重建 697 项索引。四轮对照逐条核对 949 项文档、资产、修订、状态和字节，结果一致。16 个已撤销身份仍收到 401，读者、编辑者和管理员请求试点的固件目录均收到 403。原有 CoreS3.stl 修订 1 的链接仍读到旧修订，默认搜索指向补齐出处的修订 2。用两条链接分别请求详情和原件，无原件权限的管理员收到 403，已撤销的身份收到 401。两个实例按读者、编辑者分别核对 6 个和 8 个 MCP 工具、30 条事实、20 个历史问题。另按产品表核对的 2,580 个重量与尺寸单元格全部一致。

另以同版程序在隔离集合分别经 HTTP、MCP 领取 16 MiB 固件，SHA-256 与下方基线相同。esp32sim 从 ROM 启动，模拟第 4、6 秒的帧均与归档匹配，76,800 像素发生变化。属于 **virtual-device validation**。未测实机、射频或电气特性。

下方保留首次试点记录，数据规模、性能和版本按各轮单独读取。

## 首次试点的目标与范围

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
