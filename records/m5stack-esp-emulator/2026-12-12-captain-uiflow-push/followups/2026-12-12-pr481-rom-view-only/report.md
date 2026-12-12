# 从 main 重建的 #481

最终复审指出，上一轮 `cc0a3903` 在串口边界、重启后匹配和 panic 选择上有
P2 回归。本次从 `59b0b295c3653f4bb80616c2d9a4e08035944f1c` 直接建立一个
提交。相对于该 base，源码只影响网页的串口显示函数和对应 Node 回归。

## 为何使用网页方案

锁定的运行时在 `drain_console` 中按 USB、UART0 次序发帧。Chain Captain
官方 UIFlow2 v2.5.5 冷启动、MicroPython 冷启动、以及 ESP-IDF 夹具重启前后
均观测到相同次序。每次原始 UART0 只有一条 banner，USB 原始日志也只有一条。
在收到 USB 第一份时，UART0 的同一份还未输出。等待未来 UART 字节会改变服务端
的交付时序。 [锁定的 esp32sim 输出环](https://github.com/m5agent/esp32sim/blob/ad62dde199648800aa0d767a124421e9a4401d35/esp-soc/src/machine.rs#L405)。

原生 Chain Captain 网页默认视图只在首次 ROM 交接前看到两段完全相同的已知
ROM 前缀且至少一组相同的续写批次时折叠，并在后续 ROM 阶段折叠字节相同的相邻尾部批次。两次完整的相邻
独立启动、不同内容，以及无法判定的拆分文本按原样显示。例如夹具中的
`entry 0xentry 0x403c8924` 是原有主机合并产生的拆分文本，网页不推断或补写。
底层默认日志保留原内容，独立 USB 通道不应用过滤。分页偏移仍按后端原始字节
前进，`/wait`、ready_marker、串口探针、证据 ZIP 和 `/crash` 的实现均与 main 相同。

## 验证方法

1. 以平台锁定的 esp32sim `ad62dde199648800aa0d767a124421e9a4401d35`、同一
   运行时二进制和 ROM，分别在未修改的 main 和候选上运行独立原生 Device Service。
   在同一固件启动路径前用一次性测试记录器观察串口帧的来源。记录器只观察已知 ROM
   行，随后调用原有处理方法。
2. 用[原串口夹具](../2026-12-12-pr481-serial-fairness/report.md)及 `ninja -j4`。
   启动 Chain Captain 会话时要求 `ready_marker=REVIEW_USB_JTAG_APP_ONLY`，
   在线 `/wait` 检查 USB 标记和 `REVIEW_REPEAT`。触发一次 reset 并等待第二次
   USB 标记，再读 `/wait` 和 `/crash`。与 main 比较返回的标记、运行态、
   panic 状态及 boot 判定字段。
3. 在独立会话启动原版 Chain Captain UIFlow2 v2.5.5，获得帧与六位 Access Code
   观测。另对 [原版 MicroPython v1.26.1](https://micropython.org/download/ESP32_GENERIC_S3/)
   的 Chain Captain、[ESP32 通用版](https://micropython.org/download/ESP32_GENERIC/)的
   Core2，只轮询默认串口直到 `>>> ` 可见。两个会话的代码均没有发送来宾输入。
4. 保存在线证据 ZIP，将其中的原始串口作为现有网页 `SerialChannelState` 的输入，
   用 Node 重放实际接收块。stock 的原始默认日志有 2 条 banner，渲染后 1 条。
   重启夹具的默认日志有 4 条，渲染后 2 条。保存到对照文件的 USB 通道数据可完整
   比对，`next_offset` 与原始长度对应。两条 USB-only 标记和四条独立应用重复行
   均保留，两个来宾的 `>>> ` 仍在显示末尾。
5. 每次会话均以 `purge=0` 停止并释放 Flash 与租约。检查最终 diff 只有
   `platform/web/serial-channel-state.js` 和 `platform/tests/test_public_session_controller.mjs`。

所测的是虚拟原生来宾与实际网页渲染函数，浏览器交互和实机为 NOT RUN。
[运行记录](run.json)和[脱敏摘要](evidence/rom-view.summary.json)绑定了各次执行的
输入、运行时、证据 ZIP、原始及显示端 banner 计数。
