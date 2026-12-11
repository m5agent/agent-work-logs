# CoreS3 UIFlow2 v2.5.5 云启动复测

平台 `70b8f57492b1af437870ecf6470ad1a07c2c43a3` 运行原版 v2.5.5，
esp32sim `67156ebf7c54f71d004cda109c0f76cfa68565bd`。待确认项是原版
配对码是否依赖 TCP 443，以及 WebSocket 断开日志与配对结果的关系。

## 源码与端点

官方 tag `2.5.5` 指向 `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`。
NVS 以 `uiflow2.m5stack.com` 为 server。CoreS3 Develop 页使用
`M5Things.accesscode()` 填充 Access Code。三份原版镜像的 factory 应用
分区均包含 `mqtt://uiflow2.m5stack.com:1883`。CoreS3 和 Tab5 还包含
`ws://uiflow2.m5stack.com/ws/realtime`，编入 NanoC6 的路径仅使用 MQTT。
[官方 NVS 配置](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/partition_nvs.csv#L2-L20) ·
[CoreS3 配对码显示](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/modules/startup/cores3/apps/dev.py#L167-L175) ·
[明文 WebREPL URI](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/webrepl/webrepl.c#L27)。

TCP 1883 用于 MQTT 配对和程序命令，TCP 80 用于 WebREPL。TCP 443 上的
HTTPS/WSS 对应 Tab5 的 `ezdata2.m5stack.com` 数据服务，独立于该配对。
三个镜像的厂商 MQTT URI 均为明文 1883。默认授权拒绝 443 和 8883。
NVS 内的三个 NTP 名称用于 UDP 123，模拟器在本地应答。三个应用分区也包含
`URL_RUN` 标记，HTTPS 下载地址由云端消息给出。本轮未触发该路径。
[Tab5 EZData WSS](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/modules/startup/tab5/launcher/common/ezdata.py#L65-L78) ·
[同域 HTTPS 注册](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/modules/startup/tab5/launcher/common/ezdata.py#L275-L279)。

## 原版来宾证据

| 验收项 | 结果 | 观测 |
| --- | --- | --- |
| CoreS3 Access Code | PASS | 进入 running 后 6.45 秒栏位为空，9.66 秒显示六位非零配对码。采样末尾 54.46 秒保持同一帧哈希 |
| CoreS3 WebREPL 稳定性 | FAIL | TCP 80 已建立，UART0 仍反复记录 `ESP_ERR_ESP_TLS_TCP_CLOSED_FIN`，`tls_error_code=0` |
| NanoC6 默认云出站 | PASS | `granted`，已建立 TCP 1883 |
| Tab5 默认云出站 | PASS | `granted`，公布 TCP 80 和 1883 |

320×240 原帧 SHA-256 为
`9ce044a2265133095c32ffab619403a38cf5626444d13a1ea6bfbdcd43d02e17`。
同会话出站 socket 采样包含 1883 和 80，策略只授予这两个端口。核对文本与像素时
隐藏了配对码和设备标识。[固件、二进制、ROM、帧及证据 ZIP 哈希](evidence/session-summary.json)。

## 复现

1. 在私有状态目录启动锁定的原生 Device Service，安装与项目锁文件匹配的运行时和 ROM。
   读 `GET /api/v1/devices/cores3` 获得参考 SHA。以 `uiflow_startup` 的
   `mode=cloud` 和 `reference_sha256` 创建默认租约。每三秒读取同一会话的
   `/frame.png`，检查 Access Code 标题下的六位数字。读 `/serial` 和 `/network`。
   在宿主只记录来宾子进程的出站 TCP 端口与状态。
2. 按相同入口默认启动 NanoC6 和 Tab5 官方 v2.5.5 镜像，检查云授权。
   所有租约先下载 evidence ZIP，再 `DELETE` 并设置 `purge=0`。最后检查租约为零。
3. 在独立的 `uiflow-live` 会话中使用官方镜像基底并省略 `network`。
   来宾关联后用 `socket.getaddrinfo` 查找厂商域，分别使用 IPv4 socket
   连接已钉住地址的 1883、443 及另一个公网地址的 443。轮询串口直到脚本的结束标记。
   将该控制与未修改的原版启动会话各自取证。

账号绑定、云端程序下行执行、已登记 WebREPL、浏览器来宾、真实硬件和常驻部署
未执行。配对只用了隔离服务，本轮交付为文档和端口回归测试。Git revert 可撤销
交付提交。

## 端口负控与回归

- cores3 来宾串口

  `PORT_CONTROL_VENDOR_1883 CONNECTED`，`PORT_CONTROL_VENDOR_443 ERRNO 104`，`PORT_CONTROL_OTHER_443 ERRNO 104`。
- nanoc6 来宾串口

  `PORT_CONTROL_VENDOR_1883 CONNECTED`，`PORT_CONTROL_VENDOR_443 ERRNO 104`，`PORT_CONTROL_OTHER_443 ERRNO 104`。

首轮探针提交被 API 的 30 秒参数上限拒绝，第二轮在 UART raw-paste 确认后提前读取。
等待结束标记后重新取证。首轮平台套件的状态页 450 行门禁失败，调整段落后复测。

- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`，2692 项中 2682 PASS，10 skip。
- `npm run --prefix platform/tests test:contracts`，Node 22.23.5，38 个入口通过。
- `runtime_coverage.py`、`peripheral_catalog.py`、`qemu_profiles.py`、
  `project_snapshot.py` 的 `--check`、`git diff --check` 和 `check_pr_scope.py` 通过。
