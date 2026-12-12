# #481 换源换行与长行等待的边界

评估范围为 [现有平台 head](https://github.com/m5agent/m5stack-esp-emulator/commit/7c1a69fa443a4a50eb40c858fa7fd097e9999747)。规则 1 要求在不同来源间切换且上一段没有换行时补一个换行。同一来源保持连续。规则 2 仅将另一来源的完整行保留到已有长行完成或 500 ms 窗口到期。现有窗口检查的是还未输出的字节数，从 `4,096` 开始。 [4 KiB 阈值和空闲时间](https://github.com/m5agent/m5stack-esp-emulator/blob/7c1a69fa443a4a50eb40c858fa7fd097e9999747/platform/tools/device_service_esp32sim.py#L1314-L1316) · [截止时间计算](https://github.com/m5agent/m5stack-esp-emulator/blob/7c1a69fa443a4a50eb40c858fa7fd097e9999747/platform/tools/device_service_esp32sim.py#L1363-L1375)。

## 最小反例

在检出该 head 后使用 `PYTHONPATH=platform/tools python3 <记录目录>/code/rule-boundary.py`。脚本从实际 `MirroredConsole` 读取计时和缓冲状态，在已知输入顺序上计算两条规则给出的输出。原始分路捕获字节也经过断言。它是确定性回放，以下毫秒值是设定的模拟时钟。

| 时间 | 4,095 字节前缀 | 4,096 字节正对照 |
| --- | --- | --- |
| 0 ms | UART0 写入未终止前缀，空闲窗口 90 ms | UART0 写入未终止前缀，空闲窗口 500 ms |
| 90 ms | 默认流已经公开前缀 | 前缀仍在 UART0 缓冲 |
| 200 ms | USB 完整行必须立即输出。规则 1 先补换行 | USB 完整行按规则 2 等待 |
| 400 ms | UART0 后缀到达，前缀、USB 行、后缀成三行 | UART0 前缀和后缀先组成一行，再输出 USB |

对于 4,095 字节，规则 1 能防止 USB 标记与前缀占同一行。要求同一条 UART 行原样完整，则需等后缀再发表 USB 完整行。这个等待与规则 2 对窗口外完整行立即转发的规定冲突。已有流采用追加及偏移量读取，前缀一旦公开便无法重新和后缀拼成同一行。回放也单独验证了普通提示符换源得到两行，同源 `>>> print(2387+17)` 保持原样。

## Virtual-device validation

使用平台锁定的 esp32sim `ad62dde199648800aa0d767a124421e9a4401d35`，带 S3 与 classic ROM 的独立服务。复用[此前串口夹具及构建说明](../2026-12-12-pr481-serial-fairness/report.md)，保留原有 4,312 字节及 REPL 类提示符用例。在原 `uart_write("_UART_SUFFIX\\n")` 调用之后，增加下面的边界输出，再用 `ninja -j4` 构建。隔离虚拟 AP 与夹具的 STA 参数匹配。

```c
static char edge[4096];
memset(edge, 'F', sizeof(edge) - 1);
memcpy(edge + sizeof(edge) - sizeof("REVIEW_EDGE_PREFIX"),
       "REVIEW_EDGE_PREFIX", sizeof("REVIEW_EDGE_PREFIX"));
uart_write(edge);
vTaskDelay(pdMS_TO_TICKS(200));
usb_write("REVIEW_EDGE_USB\n");
vTaskDelay(pdMS_TO_TICKS(200));
uart_write("_4095_SUFFIX\n");
```

在同会话做一次服务重置并查看两次启动的 `serial.log`、`uart0.log` 和
`usb-serial-jtag.log`。原始 UART0 中两次完整保留精确的 4,095 字节前缀加后缀，
默认流两次拼入 `REVIEW_EDGE_USB`，两次拼接
`REVIEW_UART_PROMPT> REVIEW_LIVE_USB`。同一夹具中原来的两条 4,312 字节行保持完整，
独立重复行计数为 4/2/2，USB-only 为 2/0/2，ROM banner 为 2/2/2。计数依次为默认、UART0、USB。

Chain Captain 和 Core2 使用[同一套原版 MicroPython 镜像导入方法](https://github.com/m5agent/m5stack-esp-emulator/blob/7c1a69fa443a4a50eb40c858fa7fd097e9999747/tests/firmware/uart_repl_prompt/README.md)。
两台均在来宾输入前通过默认流读到 `>>> `。独立候选的测试钩子每次向原生控制通道
发送一个 UART0 字节，等待默认流出现精确回显后才发送下一个字节。两台均逐字符保留
`print(2387+17)`，然后返回 `2404` 与新提示符。随后分别导出同会话串口 ZIP。

原版 Chain Captain UIFlow2 v2.5.5 帧验证六位 Access Code 和一条默认流 ROM banner。
首次取帧早于面板出帧，返回 409。独立复验等待帧可用后重新验证。所有会话均停止并释放
虚拟 Flash，对应服务退出。见[证据摘要](evidence/console-boundary.summary.json)。

全量检查在未修改的平台 head 上执行，见[运行记录](run.json)。无生产代码变更、推送、
合并或部署。已验证的串口边界冲突保留，不按旧 head 的其他检查通过而关闭。
