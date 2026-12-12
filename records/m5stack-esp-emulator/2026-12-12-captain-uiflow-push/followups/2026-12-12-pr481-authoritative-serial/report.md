# Chain Captain 合并控制台与原始标记

[前一轮对照](../2026-12-12-pr481-boundary-conflict/report.md)中，两次启动的
4,095 字节 UART0 原始行均完整。同一会话的默认流两次让 USB 行插进 UART 行。
独立的短提示用例两次出现 `REVIEW_UART_PROMPT> REVIEW_LIVE_USB`。

候选根据已发表片段的来源插入换行。同源回显保持连续。4,095 字节的未换行片段
达到短空闲条件后可以发表，此后若 USB 先输出，默认流显示前缀、USB 行和 UART
后缀三行。仍未发表且至少 4 KiB 的部分行进入一次 500 ms 续写窗口。另一来源的
完整行由原有分路日志与偏移量保留，待当前长行结束或窗口到期后释放。持续输入
不会延长已开启的 500 ms 窗口。原始捕获保留逐源字节，不添加换行。

Device Service 的启动和在线就绪、板级 QOM/输入等待以及网络证据的串口标记
独立搜索默认流、UART0、USB Serial/JTAG。UART0 使用与 USB 相同的鉴权和有界
分页。崩溃诊断在混合板型上优先采用原始的 panic 与转储证据。固件矩阵在同一
会话的可用通道独立匹配就绪、必要和禁止标记。

## 验证步骤

1. 使用[平台验证提交](https://github.com/m5agent/m5stack-esp-emulator/commit/cc0a390369bad994ff592063e840716525a88ec4)、
   锁定的 esp32sim `ad62dde199648800aa0d767a124421e9a4401d35` 和相应 S3/classic ROM。
   使用独立的 Device Service 状态目录，保留每次会话的串口及证据 ZIP。
2. 使用 ESP-IDF v5.5.5 重建 `code/` 夹具，复用[之前的构建命令](../2026-12-12-pr481-serial-fairness/report.md)
   和 `ninja -j4`。隔离 STA 网络参数由环境变量提供并与候选的虚拟配置一致。
   上传 Chain Captain 镜像，启动会话时设 `ready_marker=REVIEW_EDGE_PREFIX_4095_SUFFIX`。
   来宾进入 running 后再以 `/wait` 搜索这一串及 `REVIEW_EDGE_USB`。读取
   `/serial?channel=uart0`，确认完整标记只存在原始 UART0。在同一会话调用一次
   reset，读到第二次 USB 标记后从 ZIP 核对两个启动周期。
3. 两轮默认流都有完整的三行 4,095 字节序列和一对分开的提示符/USB 行。原始 UART0
   两轮各保留一条 4,095 字节前缀加后缀的整行。两条 4,096 字节前缀加后缀的
   UART 行各先于等待的 USB 行输出，4,312 字节回归两次均完整。默认/UART0/USB 的
   ROM banner 数为 2/2/2，重复行 4/2/2，USB-only 行 2/0/2。
4. 运行[原版 MicroPython 提示符用例](https://github.com/m5agent/m5stack-esp-emulator/blob/cc0a390369bad994ff592063e840716525a88ec4/tests/firmware/uart_repl_prompt/README.md)。
   候选在 Chain Captain 和 Core2 上首先从默认流读到未换行 `>>> `，随后逐字节
   向模拟 UART0 输入 `print(2387+17)`。每个字节的回显只出现一次并维持顺序，
   两次回显均返回 `2404` 和下一提示符。测试钩子只通过实际模拟控制连接发送
   字节，控制台输出来自原版来宾。
5. 官方 Chain Captain UIFlow2 v2.5.5 的默认流、UART0 和 USB 各有一条 ROM banner。
   帧检测识别六位 Access Code，TCP 审计允许 MQTT 1883。记录只保留位数和帧哈希。
   全部会话在在线证据导出后用 `purge=0` 停止，释放租约与虚拟 Flash。

全量与定向检查见[运行记录](run.json)。逐会话固件、运行时、ROM、ZIP 哈希见
[脱敏摘要](evidence/serial.summary.json)。候选服务已关闭。物理硬件、浏览器实际
运行、CoreS3 USB CDC 提示符和真实账号云下发为 NOT RUN。
