# Chain DualKey 的电池标注与 UART 网名

## 资料与复现

下载Chain DualKey 产品页的 3 张 PNG、PDF 和中英日 Markdown，按此顺序记录[文件摘要和回读](evidence/input.json)。前两种格式分别查看第 1 页框图，网页 350 mAh，PDF 200 mAh。Linux 访客用 pypdf 7.4.2 读取 PDF，检查每份 Markdown 规格和串口表。只替换已改变的第一张 PNG。

对比第 3 页 R63、R64 和 U27、U28。GPIO47 经 R63 接 UART1_TX，GPIO48 直连 UART1_RX。以 [UserDemo](https://github.com/m5stack/M5DualKey-UserDemo/blob/6f8e3cca24f2537b3dc5252df8064db9fd9a3264/main/chain_bus/chain_bus.cpp#L1298-L1308) 的两个 begin 调用、头文件宏和 ChainCommon::begin 函数体运行 C++20 回放，UART 驱动替身校验 115200 并记录 uart_set_pin。UART1 为 TX48、RX47，与表格一致，和上述网名不同。UART2 为 TX6、RX5。未验证实板、线缆、电池实装或可互连性。

用两版结构化文本分别装入 SQLite 并按各自图纸摘要执行 local-6 的 _rows。要求词组全部出现在同一段，[五组](evidence/cases.json)从 0 到 5。第二遍生成未改变文件。分支和本地合入 20 项修订后各 22 项单元测试通过。此结果不衡量线上回答质量。
