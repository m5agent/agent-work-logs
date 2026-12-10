# UIFlow2 原生云出站复审报告

## 审查范围

候选为 [esp32sim #55](https://github.com/m5agent/esp32sim/pull/55) 和 [Device Service #449](https://github.com/m5agent/m5stack-esp-emulator/pull/449)。fork 的基线为 `6647ee1b0f923af638447b461299b08086451a7a`，平台基线为 `f3f88f2e907ffdaf0b03000e45dc894999fb9a53`。

源码核对了固件准入、解析器和固定地址、协议与端口、宿主套接字、退出配置及文本契约。工作记录中的动态证据覆盖六个常规路径。默认授权的固件来源和 DNS 故障边界仍需复核，两个 PR 保留在开放状态。源代码评审的范围与运行结果分别记录。

官方 NVS 固定到 UIFlow2 域名。WebREPL 采用同一域名的明文 WebSocket，CoreS3 构建开启 WebREPL。独立下载和校验的 v2.5.5 固件报告的端点为 CoreS3 TCP 1883 和 80、NanoC6 TCP 1883。 [官方 NVS](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/partition_nvs.csv) · [WebREPL 源码](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/m5stack/components/webrepl/webrepl.c)

## 虚拟设备执行

1. 在平台候选源码运行 `python3 scripts/bootstrap-esp32sim-runtime.py --source <candidate-esp32sim-checkout> --rom-dir <pinned-rom-directory> --output-dir <isolated-runtime-directory> --with-c6`。安装程序核对 lock 文件和 ROM 哈希，并应用锁定的服务控制补丁。用独立令牌、状态目录和服务进程启动 Device Service。
2. 从设备目录的官方下载地址取得两份 UIFlow2 v2.5.5 镜像并核对原件哈希。通过 `POST /artifacts` 和 `POST /firmware/import` 导入，再用相应 `base_firmware_id` 和 `expected_base_sha256` 启动 `program_mode: "uiflow-live"`、`runtime: "esp32sim"` 会话。
3. 等待 `M5EMU_UART_REPL_READY`，经 `POST /sessions/{id}/program` 执行普通 DNS 和 TCP 探针。允许路径读取匿名 MQTT CONNECT 的 CONNACK。拒绝路径检查来宾错误码和独立宿主回环、LAN 监听器的接收计数。开关、Arduino 和解析器连接失败场景分别建立独立会话。
4. 读取同会话 `/serial` 和 `/network`，获取证据 ZIP 后用 `purge=0` 结束。验证六个 ZIP 的完整性和 SHA-256、会话终态以及监听器清理。

运行时二进制 SHA-256 为 `d52be30f97b04790d5d35e5f66cfe2c06da248080dc879368af4af779951cc5d`。所有行均为 **virtual-device validation**。镜像哈希区分 M5Burner 原件和实际会话镜像。 [脱敏摘要](evidence/virtual-device-summary.json)

| 场景 | 判定依据 |
| --- | --- |
| CoreS3 默认 | DNS `104.208.113.224`，MQTT `20020005`，TCP 80 成功 |
| NanoC6 默认 | 同一 DNS 与 MQTT 回复，TCP 80 返回 `ECONNRESET` |
| 默认会话负控 | 两块板的非白名单公网、供应商 TCP 443、回环和 LAN 返回 `ECONNRESET`；两只监听器均为零 |
| CoreS3 `network: null` | `DISABLED`，来宾未关联 |
| CoreS3 环境变量退出 | `M5_ESP32SIM_UIFLOW_CLOUD=0` 下 `restricted`，来宾已关联，MQTT 返回 `ECONNRESET` |
| NanoC6 Arduino | 原版示例镜像启动出现 ROM 串口，服务返回 `restricted` 与 `deny-all`；该示例的套接字探针未执行 |
| CoreS3 解析器拒绝连接 | 来宾关联并完成探针，服务返回空授权，MQTT 失败 |

`20020005` 表示 broker 拒绝匿名 MQTT CONNECT，证明了传输和协议响应层。完整配对、认证、实际云端程序下发和 WebREPL 交互为 `NOT RUN`。解析器负控覆盖普通 HTTPS 连接拒绝。操作系统解析长时间停顿、恶意报文和连接速率压测为 `NOT RUN`。

## 检查

| 项目 | 结果 |
| --- | --- |
| fork release workspace 测试（包含 ignored，过滤 external_） | PASS，通过 2309，失败 0，忽略 0，过滤 37 |
| fork native、wasm32 Clippy | PASS |
| fork `cargo fmt --all -- --check` | FAIL，基线也含相同的既有格式差异，fork 的 CONTRIBUTING 以 Clippy 为格式/lint 门禁 |
| 平台首轮 Python 3.12 + Node 26 | 2,667 项，4 个失败，11 个跳过。Node 26 拒绝现有的 `--experimental-default-type=module` 参数 |
| 平台复跑 Python 3.12 + Node 20 | PASS，2,667 项，11 个跳过 |
| Node 20 合同 | PASS |
| coverage、catalog、QEMU profiles、snapshot、PR scope 和 Git diff | PASS |
| GitHub | #449 的 platform-contracts 和 network-namespace-policy 为 PASS，#55 未报告检查 |

执行命令与仓库 CI 一致。原生虚拟设备结果仅适用于上述六个会话及对应固件哈希。两项 PR 维持开放。
