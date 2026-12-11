# CoreS3 v2.5.5 WebREPL 为什么握手后断开

## 结论

云端完成 WebSocket 握手后，依据设备 MAC 查找 deviceId。留存抓包中首次查找返回 `mac does not exist`，MQTT 返回 Access Code 后七次查找均返回 `mac has not been bound to a deviceId`。每次错误都是 WebSocket 文本消息，随后对端先发 TCP FIN。收到配对码与建立 deviceId 绑定是两个步骤。原复核的 WebREPL 稳定性 `FAIL` 仍成立，原因已定位为未绑定身份的预期拒绝。本次没有发现需要为此修改 esp32sim 的证据。

## 固件如何连接

- 官方 tag 名为 `2.5.5`，对应 `a61a29409f09f1f4bebae05e15c4bd6dcc4956b6`。本地同版本内部源码的 WebREPL 文件与公开 tag 的 Git blob 一致。CoreS3 等待网络可用后，使用 `esp_wifi_get_mac(WIFI_IF_STA)` 生成明文 `ws://uiflow2.m5stack.com/ws/realtime?role=device&mac=<已脱敏>`。连接回调只置位并记录时间。固件没有握手后认证帧、设备密钥、配对码、MQTT token 或时间戳，也没有配置 Origin 或额外鉴权头。抓包请求头与该路径一致，8 个 `Sec-WebSocket-Accept` 都通过校验。[URI 与 MAC](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/webrepl/webrepl.c#L26-L34) · [连接事件与配置](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/webrepl/webrepl.c#L368-L466)。
- 原版 WebREPL 发送 REPL 输出和每 25 秒的应用文本 `PING`，会应答文本 `PONG`。ESP WebSocket 客户端另配置每 30 秒的 control Ping、3 秒自动重连。JSON 仅处理 `clientMessage`，云端的 `type=error` 没有业务日志，串口只留下底层 FIN。ESP-IDF 的明文 TCP 读取同样把 `recv()==0` 映射为 FIN 关闭。[心跳及消息处理](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/webrepl/webrepl.c#L299-L334) · [明文 TCP EOF](https://github.com/espressif/esp-idf/blob/v5.5.4/components/tcp_transport/transport_ssl.c#L274-L302)。
- 公开 tag 保留 CoreS3 Develop 页读取 `M5Things.accesscode()` 的代码。公开 tag 未包含 m5things C 实现。同版本内部实现先等 SNTP，使用 `esp_read_mac(ESP_MAC_WIFI_STA)` 与分钟对齐时间做 MQTT CONNECT 鉴权，CONNACK 后订阅并请求配对码，把 `data.code` 缓存到设备本地。相关位置为 `m5things.c:364`、`:464`、`:2381`、`:2577`、`:2591` 和 `:2745`。此鉴权在 MQTT 通道使用，WebREPL 源码和抓包中均无相应字段。官方流程在 Web IDE 的 Connect Device 中提交有效 Access Code 和设备名。[CoreS3 屏幕取码](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/modules/startup/cores3/apps/dev.py#L167-L175) · [官方连接步骤](https://docs.m5stack.com/en/uiflow2/m5cores3/program)。

## 逐帧证据

同一隔离原生会话的原版固件参考 SHA-256 为 `60441fe0dc16ab08865ad3cb4f83bd246a6efae61536103bd915109786bd3833`，运行时提交 `67156ebf7c54f71d004cda109c0f76cfa68565bd`，执行文件 SHA-256 为 `d45d9568ce849f47b6abd97a8faa6145d30f7639046033d481df22b3bb74d9bd`。原复核仅为该次隔离启动增加私有抓包，使用量产 allowlist 和会话 NVS。屏幕显示六码，UART0 记了 8 次 `ESP_ERR_ESP_TLS_TCP_CLOSED_FIN` 和 `tls_error_code=0`。[同会话帧、固件和抓包来源](../2026-12-11-independent-review/report.md)。

| 流 | HTTP 101 帧 | 云端文本帧 | 云端错误 | 对端 FIN 帧 |
| --- | ---: | ---: | --- | ---: |
| 1 | 24 | 24 | `mac_not_found`，95 B | 25 |
| 2 | 72 | 72 | `mac_not_bound`，113 B | 73 |
| 3 | 83 | 83 | `mac_not_bound`，113 B | 84 |
| 4 | 94 | 96 | `mac_not_bound`，113 B | 97 |
| 5 | 107 | 108 | `mac_not_bound`，113 B | 109 |
| 6 | 120 | 121 | `mac_not_bound`，113 B | 123 |
| 7 | 138 | 138 | `mac_not_bound`，113 B | 139 |
| 8 | 149 | 149 | `mac_not_bound`，113 B | 150 |

帧 37/38 是本地 SNTP，42/45 是 MQTT CONNECT/CONNACK，55/62 是配对码请求/回包。升级后的设备负载为零。两向均无 opcode `0x8`，因此没有 WebSocket Close 状态码或原因字段。对端业务理由位于 opcode `0x1` 的 JSON `type=error`。无 TCP 443 SYN。

## 模拟器侧检查

- **TCP**。两向流从 SYN 到 FIN 重组无缺字节、冲突或重传负载，8 个对端 FIN 都被 guest ACK。101 至 FIN 相隔 0–672 ms（来宾抓包时钟）。最大 TCP 负载段为 303 B，最低 guest 通告窗口为 5,456 B。运行时 allowlist 将许可流量接至宿主 TCP socket，读到 EOF 才向来宾发 FIN，读写错误使用 RST；本次无 RST。模型含 1,400 B 读出分段、5,840 B 窗口上限、300 ms 重传和 120 s 空闲回收。这些短流完成了实际收发，长连接、大段或丢包负载并未重测。[NAT 常量](https://github.com/m5agent/esp32sim/blob/67156ebf7c54f71d004cda109c0f76cfa68565bd/esp-soc/src/nat.rs#L26-L31) · [发包及 EOF](https://github.com/m5agent/esp32sim/blob/67156ebf7c54f71d004cda109c0f76cfa68565bd/esp-soc/src/nat.rs#L614-L647) · [空闲回收](https://github.com/m5agent/esp32sim/blob/67156ebf7c54f71d004cda109c0f76cfa68565bd/esp-soc/src/nat.rs#L680-L685)。
- **时钟**。本地 SNTP 以宿主时钟初始化，匹配请求 originate，答复 `02:20:24.034Z`，第二次握手的云端 HTTP Date 为 `02:20:25Z`。同会话 MQTT 返回 CONNACK 和配对码，说明该次含整分钟签名的认证通过。没有直接读取 guest RTC；WebREPL 请求本身未携时间或签名。[SNTP 实现](https://github.com/m5agent/esp32sim/blob/67156ebf7c54f71d004cda109c0f76cfa68565bd/esp-soc/src/net.rs#L236-L258)。
- **身份**。WebREPL 查询、MQTT CONNECT client ID、MQTT 发布主题和帧里的站点 MAC 全部一致。该会话未注入已登记身份，既有 API 回执不含来宾 eFuse 寄存器读回；源码中服务将会话 MAC 传给运行时，S3 用它初始化 eFuse。抓包中的值仅用于内存比较。[服务会话 MAC](https://github.com/m5agent/m5stack-esp-emulator/blob/0ab124466f72790279c77dfe6862bb9bc4d85b37/platform/tools/device_service_esp32sim.py#L749-L760) · [S3 CLI](https://github.com/m5agent/esp32sim/blob/67156ebf7c54f71d004cda109c0f76cfa68565bd/cli/src/lib.rs#L669) · [eFuse 编码](https://github.com/m5agent/esp32sim/blob/67156ebf7c54f71d004cda109c0f76cfa68565bd/esp-periph/src/efuse.rs#L5-L14)。

## 回放和边界

在平台 `0ab12446` checkout 指定 `PYTHONPATH=platform/tools`，用 Python 3.12+ 运行 [pcap-audit.py](code/pcap-audit.py)，位置参数依次为私有 `station.pcap`、诊断会话 JSON 与 UART0 文本。平台的现有解析器负责 TCP 重组、HTTP 升级校验和带掩码的 WebSocket 解码。脚本输出[脱敏摘要](evidence/pcap-summary.json)，原件为 17,081 B，SHA-256 为 `247e9c4b3e11cf33519da8654a98c3a1aae9f8e33db4b130e631a700db6bbb56`。私有原件包含设备身份、Access Code 与 MQTT 凭据。Python 观察器 27 项通过，Node 契约 1 项通过。Node 26 首次启动因传入已移除的参数退出，去掉该参数后执行通过。

`NOT RUN` 本轮未拉起新来宾，也未做账号绑定、绑定后的长连接、云端 REPL 指令往返、物理硬件、浏览器来宾、eFuse 直接读回或云端实现检查。当前归因无需测试账号。若另行验证绑定后行为，需在受控 Web IDE 中对同一获准的测试设备身份完成配对，再保留 `deviceConnected`、命令与输出、跨 120 秒的 control Pong 和关闭方向。历史已登记会话曾因无 control Pong 在更长时间后断开，该失败不属于本次身份拒绝。[历史绑定对照](https://github.com/m5agent/m5stack-esp-emulator/blob/0ab124466f72790279c77dfe6862bb9bc4d85b37/docs/evidence/2026-11-14-uiflow-cloud-identity/README.md)。
