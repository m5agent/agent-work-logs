# 拆分取证与串口修复

## 独立出站取证

esp32sim #75 的两项 GitHub Actions 作业均通过。复查的 head 和合并后的文件树一致。用合并提交构建候选，平台 #482 直接基于 main，并固定同一提交与 `m5-milestone-tcp-egress-audit-20261212`。此前叠在 #481 上的串口代码与串口测试均未进入 #482 的独立差异。

启动原版 Chain Captain UIFlow2 v2.5.5，等待会话事件记录允许的 TCP 1883 SYN。画面通过本地 OCR 验证六位 Access Code，只留位数与帧摘要。原版默认串口依主线行为仍可见双份 ROM banner。

独立 ESP-IDF v5.5.5 夹具连接受限虚拟 STA。来宾通过 lwIP 向 TEST-NET 测试端点的 TCP 443 发送 32 次连接，短暂停顿后发送 4 次并打印 `REVIEW_TCP_FINAL_36`。最后一批触发前先观察到 32 条样本。验证以下独立会话：

| 路径 | ZIP 和终态证据 |
| --- | --- |
| 导出后停止 | ZIP 在完成标记后 40.1 ms 返回，36 次拒绝、4 条省略，32 条样本均为 `restricted_network`。 |
| 直接停止 | 终态在完成标记后 36.5 ms 可读。历史和 ZIP 均为 36 次拒绝、4 条省略。 |
| 挂起自有运行时后停止 | 保留最后一次 32/0 观测。事件与 ZIP 含 `tcp_egress_flush_failed`，摘要含 `complete: false`，原因为 `runtime_control_closed`。 |
| 杀死自有运行时 | 正常清理后的失败会话保留同样的不完整标记和原因。 |

读 `GET /api/v1/sessions/{id}/events`，用 `GET /api/v1/sessions/{id}/evidence?include=manifest,serial,network` 取 ZIP。直接停止用 `DELETE /api/v1/sessions/{id}?purge=0`，再查相同历史。事件及 ZIP 的元数据仍受 `serial.read` 约束。TCP 端点策略与可执行 Flash 测量保持一致。

SHA-256 核对的 NanoC6 R1 ELF 与合并镜像通过现有 `tests/firmware/c6_coex/run_service.py --mode coex`。通过四次 ICMP 往返、DHCP ACK 和 BLE ATT 读取，保存 pcap 摘要。

## 独立串口分支

原 #481 匹配近期两路相同的文本，应用阶段相同的独立字节也可能折叠。在 4 KiB 后先把 UART 前缀写入默认流，也允许 USB 在后续 UART 块前插入。

新版本分别识别 UART0 和 USB 的 ROM 标记及 ESP-IDF 二级 bootloader 输出，只在同一次启动的明确阶段配对。应用字节没有去重。若默认流已有一条未结束的行，使用两路原始日志保存未提交数据的偏移，直到续段结束后接入另一源，停止时按源收尾。匹配队列和每次读块有上限，两路原始日志一直可单独读取。

独立夹具在进入应用后先后间隔 150 来宾毫秒从 UART0 和 USB 发出相同的 `REVIEW_REPEAT`，并分别从 USB 控制器发出 `REVIEW_USB_JTAG_APP_ONLY`。再送出 4,300 UART 字节，用 `REVIEW_SPLIT` 结尾，等待后发送 USB 行，最后补上 UART 的 `_UART_SUFFIX` 及换行。原始和修复候选使用同一镜像与原 #481 运行时固定版本，观察到：

| 观测 | 原 head | 修复 head |
| --- | --- | --- |
| 默认流的独立应用行 | 1 | 2 |
| 默认流内连续的 UART 行 | 0 | 1 条，4,312 字节 |
| USB 独有标记默认、UART0、USB 次数 | 1 / 0 / 1 | 1 / 0 / 1 |
| 原版 Chain Captain 默认流 ROM banner | 独立复查为 1 | 1 |

初次独立行测试的 UART 库追加 CR，USB 只发 LF。两路字节不同，因此这一轮没有重现折叠，仍重现了跨块插入。改用两路相同 CRLF、同一构建重新比较原版和修复候选。原版固件验证采用 UIFlow2 v2.5.5。

## 边界与恢复

所有候选停止并释放 Flash。公开记录只保留观察值及原件 SHA-256。脱敏字段包括地址、访问码、内部会话及运行时进程标识。物理硬件、浏览器来宾、实际云下发及原生 P4 中断取证为 NOT RUN。平台两个 PR 保持打开。串口及审计变更由各 PR 独立复核和回退。

## 自动化结果

#482 在 Node 22.23.5 下共收集 2714 项，通过 2703 项，跳过 11 项。
#481 共收集 2711 项，通过 2700 项，跳过 11 项。
Node 合约、四项生成校验、`git diff --check` 和 PR 范围检查均通过。
运行时两项 CI 作业在复查通过的 head 上成功，合并树相同。合并提交用于平台原生候选，
未重复运行 Rust 全套。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm --prefix platform/tests run test:contracts
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```
