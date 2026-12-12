# Chain Captain 默认串口的未换行 MicroPython 提示符

先对照 `8cdf3dfc4b2022e242f33b3c70af7875d3cc5a25`，再验证 PR #481 的
`7c1a69fa443a4a50eb40c858fa7fd097e9999747`。同一 Classic/S3 运行时构建的提交为
`ad62dde199648800aa0d767a124421e9a4401d35`，宿主二进制 SHA-256 为
`2a32eae7748b101934cb85249e7f673fac1ea62b126ae6a6feaaa288edf065bf`。

## 行为与对照

旧实现仅在某源收到换行、会话重置或停止时把未换行片段写入默认流。
Chain Captain 首次启动原版 MicroPython v1.26.1 后，在线证据的 UART0
日志以 `>>> ` 结尾。观察默认流 15 秒，期间无提示符。停机后的同会话默认流
读到了原提示符。

初次候选对所有片段统一采用 90 ms 空闲窗口。真实提示符出现，但同一 ESP-IDF
长行夹具的默认捕获记录为 `REVIEW_SPLITREVIEW_OTHER_USB\n_UART_SUFFIX`。
最终候选让每个源用自己的空闲截止时间，普通片段为 90 ms，4 KiB 及以上的
片段为 500 ms。两路完整行仍立即输出。到期、主动重置或停止时提取剩余片段，
已经提前输出的片段不会被当成新的 ROM 行。此处的连续性覆盖经验证在窗口内返回
的长行，长期静默的未终止输出会正常公开。

## 可复现步骤

1. 使用平台锁定的 esp32sim 与 S3/classic ROM。分别运行对照和候选的独立
   Device Service，在各自状态目录下记录来宾输出。
2. 下载原版 MicroPython v1.26.1
   [ESP32-S3](https://micropython.org/download/ESP32_GENERIC_S3/) 与
   [ESP32 / WROOM](https://micropython.org/download/ESP32_GENERIC/)。
   使用[本次测试脚本与命令](https://github.com/m5agent/m5stack-esp-emulator/blob/7c1a69fa443a4a50eb40c858fa7fd097e9999747/tests/firmware/uart_repl_prompt/README.md)。
   Core2 原版载荷写入 Flash `0x1000`，以前导擦除字节组成导入镜像。初次把
   该文件按零偏移提交时，镜像结构校验按预期拒绝。Chain Captain 原版文件放在零偏移。
3. 创建会话后仅轮询默认串口，检查最后四字节是 `>>> ` 且当前会话运行中。
   在发出任何来宾输入之前获取证据 ZIP 并复查。Chain Captain 在 347.5 ms 首次
   读到提示符，Core2 在 1,532.0 ms 首次读到提示符。时间从会话创建请求前计起，
   包含固件启动和轮询。两台设备均在默认流及在线 ZIP 中读到提示符。
4. 用[上一轮同一 ESP-IDF 夹具的源码和构建命令](../2026-12-12-pr481-serial-fairness/report.md)
   重建验证镜像，使用 `ninja -j4`。夹具的独立虚拟 AP 配置必须匹配源指定的
   网络参数。第一次运行沿用了开放 AP 默认配置，夹具在 Wi-Fi 关联等待，随后
   用匹配的隔离配置复跑。夹具走两次启动，中途调用会话重置。候选的默认、UART0、
   USB 三路分别为 ROM banner 2、2、2，应用重复行 4、2、2，USB-only 行 2、0、2。
   两条 4,312 字节 UART 行在默认流均保持连续。每次出现未换行提示符时，
   同轮 USB 完整标记都可在默认流读取。
5. 用官方 Chain Captain UIFlow2 v2.5.5 固件建立默认会话，以帧确认六位 Access Code，
   以 TCP 决策确认 `uiflow2.m5stack.com:1883` 获准，默认、UART0、USB 三路各一条
   ROM banner。所有会话均取证后停止、释放租约与虚拟 Flash，测试服务已关闭。

平台全量及定向结果见[运行记录](run.json)，固件、ROM、帧、ZIP 各自的哈希见
[脱敏摘要](evidence/virtual-device.summary.json)。CoreS3 USB CDC 提示符按独立问题
保留。其他 NOT RUN 项见入口，变更可通过回退本次平台提交恢复。
