# 原生云出站复审修复报告

## 改动

平台按设备登记官方整镜像 SHA-256 和确定性 Flash 擦除填充哈希。直接上传校验实际运行镜像，
组装与实时编程取服务自行验证的基底哈希。兼容性描述符供固件和 NVS 判断使用。未登记的镜像
默认限制为本地 AP，并公开会话拒绝原因。放行后只允许为该镜像选中的 vendor IPv4/端口/协议元组。
厂商可以在来宾发起的明文连接上收发应用数据，宿主路由与解析服务属于信任边界。

服务以五秒子进程期限包住 DNS 解析、TCP、TLS 和响应读取。每个会话只解析一次厂商名称。
没有可用地址时保留本地 DHCP、模拟 SNTP 和其他名称的模拟 DNS。运行时对失败的厂商名称返回
NXDOMAIN。运行时 pin 保留 `net-allowlist` 能力。部署者可用 `network: null` 禁用网络，
或用 `M5_ESP32SIM_UIFLOW_CLOUD=0` 关闭默认云出站。

## 复现与结果

1. 以平台 `07d258055ae94c15775068ad5732e55e6c151b38` 的源码运行
   `python3 scripts/bootstrap-esp32sim-runtime.py --source <runtime-checkout> --rom-dir <verified-rom-dir> --output-dir <isolated-runtime-dir> --with-c6`。
   runtime 源码为 `d740b492428d3ed0ba857c3232864067410bb48f`，二进制 SHA-256 为 `f167de1f8e606adc695f07ae8dbb46465149ac9366caa210e6533e94ee6c01ac`。
2. 从设备目录下载 CoreS3 与 NanoC6 官方 v2.5.5 完整镜像。上传至独立服务
   `POST /artifacts` 和 `POST /firmware/import`，用返回的固件 ID 和规范化 SHA-256 创建
   `program_mode: uiflow-live` 会话。省略 `network`。来宾通过 MicroPython
   `network.WLAN.isconnected()`、`socket.getaddrinfo` 和 TCP 套接字观测请求。
   对 MQTT 仅发送匿名 CONNECT 并读取 CONNACK。
3. 负控以擦除字节补齐 CoreS3 原件到板载 Flash 大小，修改最后一个擦除字节，保留应用和
   描述符。经实时编程与普通 merged 上传建立独立会话。慢速解析器使用本地受信 TLS 证书，
   返回 DNS JSON HTTP 头和不足声明长度的响应主体，并持续缓慢送出字节。
4. 读取同一会话的 `/serial`、`/network` 和证据 ZIP。停止时使用 `purge=0`，验证会话
   终态和证据 ZIP。日志摘要只保留探针与启动标记，原件按 SHA-256 和长度索引。

| 场景 | 观测 |
| --- | --- |
| CoreS3 默认 | `FOLLOWUP_WIFI True`，`FOLLOWUP_MQTT_REPLY 20020005`，TCP 80 可达，443 被拒 |
| NanoC6 默认 | `FOLLOWUP_WIFI True`，`FOLLOWUP_MQTT_REPLY 20020005`，TCP 80 和 443 被拒 |
| CoreS3 篡改镜像 | 上传及实时编程均为 `restricted` 与 `unrecognized_image`。实时编程来宾仍关联 AP |
| CoreS3 慢速解析器 | TLS 请求 1 次，stub 在 5.531 秒时在 stub 的下一次写入观测断开，授权为空，来宾 DNS 失败，Wi-Fi 仍关联 |
| CoreS3 显式断网 | `DISABLED` 和 `FOLLOWUP_WIFI False` |

`20020005` 是匿名 MQTT CONNECT 的未授权回复，证明 TCP 和 broker 协议响应。
追加使用已验证的串口启动脚本从组装入口复跑，来宾输出 MQTT 回复 `20020005`。
首轮运行包遗漏白名单 feature，CoreS3 返回 `runtime_unsupported`，补回能力后重新构建
复测。首个组装探针已获得云授权，但等待来宾结束标记超时，保留其证据摘要。

## 检查

- 定向平台及 API 版本契约 51 项通过。
- Python 3.12、Node 20 下 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`
  完成 2671 项，2660 通过、11 条件跳过。首轮唯一失败是 Markdown 与 OpenAPI 版本不一致，
  已修齐并复跑。
- `npm run --prefix platform/tests test:contracts` 使用 Node 20 通过。
- `runtime_coverage.py`、`peripheral_catalog.py`、`qemu_profiles.py`、`project_snapshot.py --check`、
  `git diff --check`、`check_pr_scope.py --base origin/main --head HEAD` 通过。
- `cargo test --locked --release --workspace -- --include-ignored --skip external_` 通过 2313 项，
  过滤 37 项。
- `cargo clippy --locked --workspace --all-targets -- -D warnings` 和
  `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` 通过。
  fork 使用本仓库风格，Rust 格式由改动审查与 Git diff 检查覆盖。

## 范围

这是 virtual-device validation。完整认证、配对、云端触发执行、交互 WebREPL、浏览器 WASM 来宾、
其他机型、真机和部署为 `NOT RUN`。复审 PR 维持开放。回滚默认云授权可使用前述运维开关。
