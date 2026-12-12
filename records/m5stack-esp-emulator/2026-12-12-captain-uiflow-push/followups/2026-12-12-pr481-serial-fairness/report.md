# #481 串口跨源等待、重启与在线取证

评审通过一个没有换行的 UART0 提示符复现了默认串口饥饿。原串口合并器在输出提示符后等待该源换行，USB 完整行被保留在原始捕获中，直到 UART0 在重启后产生新行。审计复审同时发现，活动会话的控制连接已关闭时，在线导出曾绕过有序刷新。

候选先独立成行，再向默认流输出已完成的行。原始流即时保留未完成的字节，默认流在源端换行、服务重置或关闭时输出尾部。共享重启边界在控制读线程按 ACK 顺序处理，两路丢失其中一次 ROM banner 时也能匹配后续的重启。匹配范围仅限已知 ESP32-S3 ROM 文本。所有应用行均保留。在线取证需要收到审计刷新 ACK，控制不可用时返回 503，终止历史保留最后的计数并标为不完整。

## 可复现步骤

1. 在隔离 Device Service 安装平台锁定的 esp32sim `ad62dde199648800aa0d767a124421e9a4401d35`。对照使用平台 `0d431ef4367029810860c1aeebb9c7ec0035de00`，候选使用 `8cdf3dfc4b2022e242f33b3c70af7875d3cc5a25`。双方使用同一运行时二进制与 ROM。
2. 使用 ESP-IDF v5.5.5 的 ESP32-S3 工具链。为隔离的虚拟 STA 网络配置 `REVIEW_NETWORK_NAME` 和 `REVIEW_NETWORK_KEY`，用 TEST-NET-1 文档地址配置 `REVIEW_DENIED_ADDRESS`。夹具代码把运营者配置留在本地环境。构建与合并命令在 `code/` 下执行。核对实跑镜像哈希见同会话摘要。

   ```sh
   python "$IDF_PATH/tools/idf.py" -DIDF_TARGET=esp32s3 reconfigure
   ninja -j4 -C build
   python -m esptool --chip esp32s3 merge_bin --format raw --fill-flash-size 16MB \
     -o review-fixture.bin 0x0 build/bootloader/bootloader.bin \
     0x8000 build/partition_table/partition-table.bin 0x10000 build/chain_captain_review.bin
   ```
3. 将镜像上传到 Agent 自己的 Device Service，以 Chain Captain 和受限网络启动。轮询会话的 `serial?channel=usb-serial-jtag` 直到读到 `REVIEW_LIVE_USB`，紧接着查询 `serial?channel=console`。旧实现每 20 ms 查询一次，至少 514.3 ms 内仍无该标记。主动调用会话 `POST /reset` 后出现上一轮标记。候选首次轮询即读到，观察间隔为 1.4 ms。用会话证据 ZIP 核对默认、UART0 与 USB 三路。一次重启后候选三路 ROM banner 数为 2、2、2，旧版为 3、2、2。候选每轮保留相隔 150 来宾毫秒的两个同字节行，连续的 4,312 字节跨块 UART 行和一个 USB 独有应用标记。首次基线的断言误用了修复后的 banner 数，观测值和复跑均保留。
4. 用官方 Chain Captain UIFlow2 v2.5.5 运行一轮，记录一条默认流 ROM banner、六位 Access Code 和 `uiflow2.m5stack.com:1883` 允许决策。摘要只保留位数与帧哈希。原版 CoreS3 走 `tests/firmware/cores3_stock_repl/run_service.py`，从菜单选择 App Run 并完成 CDC REPL 4,096 字节完整性检查及 `CDC_PASTE 42`。
5. 在独立运行的夹具会话上等到受限的 TCP 443 连接进入事件流。用只针对测试会话的一次性包装器，在调用原版证据方法前关闭候选的真实控制连接，并核对会话仍为 `running` 且来宾进程存活。在线 `GET /evidence` 返回 503 `runtime_control_closed`。停机后读取同会话 ZIP，确认 1 次拒绝、`tcp_egress_flush_failed`、`complete: false` 和 `runtime_control_closed`。包装器只触发断开，HTTP 错误和取证由候选代码产生。
6. 会话使用 `DELETE ...?purge=0` 停止，释放虚拟 Flash 与租约。停止两台独立候选服务。

保留 #482 的网络策略、运行时锁、事件格式和已有测试。平台验证结果见[结构化记录](run.json)，逐会话身份和证据见[脱敏摘要](evidence/virtual-device.summary.json)。需要回退时可回退 PR。真机、浏览器实际启动、真实账号云下发与部署为 NOT RUN。
