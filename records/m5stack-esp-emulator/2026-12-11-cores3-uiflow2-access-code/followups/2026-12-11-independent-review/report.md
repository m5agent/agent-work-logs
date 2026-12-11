# 平台 PR #463 独立复核

评审核对 CoreS3 原版 UIFlow2 v2.5.5 云启动显示配对码的功能边界，复查 NanoC6 默认授予及 TCP 443 拒绝。评审提交补充独立证据、NET-09 和 HTTPS 端点回归。运行时和出站策略使用原有实现。工作范围为虚拟设备验证及平台合并。

## 证据与定位

- 作者会话的三张原帧与证据 ZIP 哈希全部匹配。再次 OCR 得到空栏、六位数字、六位数字。ZIP manifest 的会话与固件字段和作者留存的会话收据相同。源码和记录只保留数字位数、哈希、大小、时间及端口。
- 独立 Device Service 使用平台 `f5f64f46a4a7e229abef875a74b91ccbcf5ff484`、运行时 `67156ebf7c54f71d004cda109c0f76cfa68565bd` 和相同 ROM。提交 `device_id=cores3`，选择 `uiflow_startup.mode=cloud`，传入设备公布的参考 SHA `60441fe0dc16ab08865ad3cb4f83bd246a6efae61536103bd915109786bd3833` 并省略 `network`。首次读取 running 和网络状态后 9.39 秒，320×240 的 Develop 页显示六位码。帧 SHA `cbcf582e60b59b07a6ff55183fe15f633c80fa7c5f0b934b1b789ccf9911c82d`。同 PID 的厂商 TCP 1883 和 80 都已建立，UART0 记录 16 次 WebREPL TCP FIN。
- 另一次 CoreS3 云启动只在隔离运行时启动参数追加私有 `--pcap`。TCP 1883 收到 CONNACK 和一条六位配对码回包。TCP 80 的明文 WebREPL 请求到 `uiflow2.m5stack.com/ws/realtime`，8 次均升级为 HTTP 101，从各连接首包算起 0.282–0.971 秒均观察到对端方向先发 FIN。同会话 UART0 记录 8 次 `ESP_ERR_ESP_TLS_TCP_CLOSED_FIN, tls_error_code=0`，28 秒窗口内 TCP 443 SYN 为零。WebREPL 稳定性为 FAIL。该日志是明文 WebSocket 读到 TCP EOF。对端内部关闭原因仍未验证。[WebREPL v2.5.5 固定源码](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/webrepl/webrepl.c#L27)。
- 原版 NanoC6 v2.5.5 省略 `network` 后获 `granted` 并建立 TCP 1883。在另一个绑定同官方基底的 `uiflow-live` 会话中，MicroPython 实际连接厂商 1883，对该固定地址和另一个公网地址的两个 TCP 443 控制均返回 `ECONNRESET (104)`。
- 每次停止前下载同会话证据 ZIP，`purge=0` 停机，活动租约归零。机器可读记录包含帧、ZIP、抓包、运行时和 ROM SHA。[独立复核证据](evidence/independent-review-summary.json)。

## 后续端点提案

Tab5 EZData 的 HTTPS 注册和 WSS 使用 `ezdata2.m5stack.com:443`。在验证实际登录和交互后，可评估向登记的 Tab5 官方镜像按功能显式授权。MQTT `URL_RUN` 使用云消息提供的 HTTPS 下载 URL。受控的真实下发需先确定下载主机及端口，只有确认云端使用该主机时才评估 `uiflow2.m5stack.com:443` 或经验证的专用下载主机。禁止按消息动态扩张或授权共享 CDN 网段。专用端点可沿用已登记 SHA、会话 IPv4 固定、精确协议端口和执行区 Flash 测量及撤权。共享 IP 需要另外约束主机名或应用层，已获准镜像的用户 Python 仍能使用对应连接。[Tab5 EZData 注册源码](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/modules/startup/tab5/launcher/common/ezdata.py#L275-L288)。

## 复现与检查

用锁定的 esp32sim 和 ROM，启动独立 `platform/tools/serve.py`。按记录中的请求依次创建 CoreS3 cloud startup、NanoC6 stock 和 NanoC6 live programming 会话。HTTP frame、UART0、network 和 evidence ZIP 用各自会话 ID 取回。抓包诊断将 `--pcap` 限定在本地私有目录，使用同一厂商端点规则。完整抓包不进公开记录。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
gh pr checks 463
```

Python 3.13.15 全量 2,692 项（2,682 PASS，10 SKIP）。Node 22.23.5 的 38 个契约脚本全通过。四项生成校验、diff 空白校验及 PR 范围检查通过。GitHub 上 platform-contracts 和 network-namespace-policy 的四个任务全部通过。平台合并提交 `0ab124466f72790279c77dfe6862bb9bc4d85b37`。

账号绑定、已绑定 WebREPL、真实云端程序下发、Tab5 EZData 功能、Tab5 独立复跑、浏览器 WASM 来宾、物理硬件和常驻发布为 NOT RUN。独立复核范围是 CoreS3 原版启动和 NanoC6 端口行为。
