# #238 META TV IR 原版 STA 复验

本轮为 **virtual-device validation**。Cardputer-ADV 使用原版 META TV IR 1.1.11 保存镜像，原 BIN SHA-256 为 `a4c465609d09150b5b77f1be52b1e91679bd73842672c8f2cf037b4a6eaa2c4d`。宿主提交 `e4e612359989792031e8ccb9eee1cdeb6f12f1f6`，esp32sim 原生提交 `f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea`，运行时二进制哈希见证据。独立 Device Service 仅配置每会话 WPA2 AP、DHCP 和固定 DNS 夹具，经受限 Unix socketpair 传输。未配置电视、HTTP、通用数据转发或公网出口。审查服务保持 shadow，提交禁用。

初次定时输入被首次启动的地区选择页截获，未发起 STA 关联。该次为输入路径诊断，不归因于网络。随后在同一来宾中逐帧确认地区、Wi-Fi 列表、夹具 SSID 和密码界面，再提交此会话专用的夹具凭据。再独立冷启动相同原版，先按画面确认地区，随后由 native `setup_inputs` 完成 STA 操作，12 项输入回执均 PASS。两次都没有发送电视控制操作。租约后的观察窗口上限为 60 秒，结束后回读网络结论和完整抓包。

| 验收项 | 两次有效运行 |
|---|---|
| 关联 / WPA2 | PASS，AP 模型记录关联，`wifi_auth` 断言 PASS |
| DHCP | PASS，回执有租约，抓包各有一组完整 DORA |
| DNS 与必需数据面断言 | FAIL，`dns_failed`，观察窗口内无 DNS 请求或响应。这是未观测到要求的事务，并未测到传输拒绝或解析错误 |
| 电视发现 | NOT_USED，无电视对端。进入组播组后未捕获发现数据报，来宾显示无电视 |
| 电视及红外控制 | EXTERNAL_DEPENDENCY / `tv_ir_peer`，未执行 |
| 隔离 | PASS，抓包哈希匹配、逐流无外部单播、无丢弃的出站访问。进程检查为零个 IP socket |

原生 setup 输入最终抓包共 14 包，协议计数为 ARP 7、IGMP 3、UDP 4。UDP 为 DHCP。两次完整 pcap SHA-256 分别为 `871604dc5e089e826f19c21cec1ce9ba4bb7302b2f64f28f3cefc04cedd86b27`、`afe215f8dc9205ca169890a0a00494720e25d0fba38a19a1efd40fb905beb164`。脱敏证据只保留协议、计数、哈希和分项结果，不发布实际输入、地址、凭据、镜像或原始包。

原版入网成功。严格 DNS 数据面验证得到确定的 FAIL，应用在无电视的网络没有生成请求。同期逐板对照已通过 DNS；这个来宾的结果不能说明模型 DNS 转发失败。34 款机型的正向、错误密码、设置输入与离线控制各 34/34。已确认原 11 条复验无 `worker_namespace_unavailable` 或 `board_not_advertised`，并使用恢复后 StopWatch 抓包替代其未运行的初次抓包。FlipHack 仍为非通过外部依赖。 [逐板验收](https://github.com/m5agent/agent-work-logs/blob/3cf99c95f600ebe2e842107c8e39a759a8345047/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-board-controls/report.md) · [FlipHack 复判及综述](https://github.com/m5agent/m5stack-esp-emulator/issues/238#issuecomment-7315465671)

独立来宾及监听已清理。没有部署改动，无需回滚。
