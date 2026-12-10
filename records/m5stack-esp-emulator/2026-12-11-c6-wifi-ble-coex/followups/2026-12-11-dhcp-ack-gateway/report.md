# DHCP ACK 约束与三会话复验

夹具使用 ESP-IDF v5.5.5 的 `bleprph_wifi_coex` 原示例，构建选项中的 ping
目的地址是原生虚拟网关。Device Service 的 restricted WPA2 AP 通过同会话
Ethernet pcap 给出 DORA 事务。校验器从初始 DHCP ACK 取出 `yiaddr` 和
选项 3 的路由器，逐项比对 UART0 租约、ICMP 的来宾输出和两向流量。
从旧抓包修改 UART 租约的负测会被拒绝，旧的 ping 地址也无法满足网关门槛。

三条会话串行执行。共存会话的来宾收到四次 ICMP 回包，中心完成广播发现、
连接、ATT 读取和断开。ICMP seq 2 至 4 发生在已建立的 BLE 链路内。
关闭 BLE 的会话仍具备 WPA2 DHCP 和四次 ICMP 回包。关闭 AP 的会话具备
BLE 广播、连接、读取与断开，DHCP 和 ICMP 回包均为零。
三条会话各自确认单次启动，先取 ZIP，再以 `purge=0` 停止并保留历史。

独立 CLI 探针使用同固件、ELF、ROM 和 esp32sim 二进制，启用
`--log-periph --debug wifi,ble,mmio`。R2 继续验证 COEX 定时器到期、
时片优先级及两路窗口冲突。共享 RF 时序、物理 RF 和浏览器 WASM 为 NOT RUN。
首轮地址判据 FAIL 及对应固件在原记录中保留，校正归因为夹具判据错误。

[复验证据](evidence/summary.json)包含全部输入身份、会话 ID、协议检查、
证据 ZIP 哈希及停止回执。[MMIO 摘要](evidence/probe-summary.json)包含偏移、
中断统计和原始 trace 的 SHA-256。会话地址均来自合成测试网络。

## 平台检查

`PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`
运行 2687 项，跳过 11 项。
`npm run --prefix platform/tests test:contracts` 在 Node v22.23.5 通过 38 项。
定向通过 56 项 Device Service、15 项 pcap、5 项覆盖、51 项文档检查。
四项生成器校验、`git diff --check` 和 `check_pr_scope` 均通过。

[夹具源提交](https://github.com/m5agent/m5stack-esp-emulator/commit/fa84f9dcc40ebf6c1f7828a4aef4431ec3deface)
