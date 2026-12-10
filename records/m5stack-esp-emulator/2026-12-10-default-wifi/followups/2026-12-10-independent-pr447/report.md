# PR #447 独立复核报告

测试平台原始头为 `034a134e0296664fbb5feaa93d8a14b528c389d3`，base 为 `4fb930cf9614e41cf50d5263f2f01099e595c0a9`。复核修复头为 `874f4d3097c1344cc3b834fe59bc9dcf3182e866`。修复涉及网页会话控制器及其契约，服务 Python 和运行时字节与原始验证轮一致。

## 发现和修复

- 工作台普通会话把取消勾选转换为 `network: null`。`PublicSessionController.start` 原先丢弃该字段，创建与重试都会走开启网络的默认路径。调整冻结的创建请求，保留字段缺省与显式空值的区别。真实控制器到客户端的测试修复前断言失败，修复后覆盖同 key 的重试。用实际控制器向运行中的隔离 Device Service 请求，CoreS3 返回 `DISABLED`，证据导出成功并停止。 [源文件](https://github.com/m5agent/m5stack-esp-emulator/blob/874f4d3097c1344cc3b834fe59bc9dcf3182e866/platform/web/public-session-controller.js#L100)
- 受限开关沿用已有运行时模式。默认 AP 的设置只在缺省字段时生成。预置仅写入匹配已知工厂 NVS 的会话 Flash，连接由原始 UIFlow2 代码或生成的启动脚本调用来宾 WLAN 驱动。串口和捕获中的 DHCP 与 DNS 来自各会话。显式旧网络模式与 StickS3 配网仍走各自路由和权限检查。 [服务源码](https://github.com/m5agent/m5stack-esp-emulator/blob/874f4d3097c1344cc3b834fe59bc9dcf3182e866/platform/tools/device_service.py#L14825)
- 原始证据逐行核对为 39 个 stock DHCP、39 个 compose DHCP 和 DNS、23 个有串口地址的会话。四个证据文件合计 128561 字节，最大单文件 52502 字节。保留三条首次失败样本。CoreMatrix、Core P4X、CardputerZero 仍由 NET-08 跟踪。 [实现轮证据](https://github.com/m5agent/m5stack-esp-emulator/tree/034a134e0296664fbb5feaa93d8a14b528c389d3/docs/evidence/2026-12-10-default-wifi)

## 原生来宾运行

原生 esp32sim 提交为 `6647ee1b0f923af638447b461299b08086451a7a`。通用二进制 SHA-256 为 `03f4fa6456ad922ca5ba4c391fc04504230db6965043dd13eddf566117a44c42`，Tab5 P4 二进制为 `4a6f80609a29a68a3b9a2dc344f926b93bf5874fb5f4a6f5ce53a090c1443c38`。ROM、板型、固件、有效 Flash 和串口/抓包哈希见[独立会话证据](evidence/network-receipts-redacted.json)。原件来自设备目录固定的官方 UIFlow2 v2.5.5 引用。Atom Lite Arduino Quickstart Log Output 原件为归档固件 `572b829860f119284ebc3a8addd17a5ef4f5dd590065c78f8a48db24dcb3f2e2`。 [Arduino 固件清单](https://github.com/m5agent/m5stack-firmware-archive/blob/9803a2ebb182082470cf9bc8485822e93bfd5a8e/devices/atom-lite/arduino-docs/quickstart-logoutput/firmware.json)

| 板型 | 会话入口 | 来宾观察 |
| --- | --- | --- |
| CoreS3 | live | 串口 `INDEP_IP True`，DHCP DORA，模拟 DNS，SNTP |
| Core2 | compose | 串口 `INDEP_IP True`，DHCP DORA，模拟 DNS |
| StickC Plus2 | compose | 串口 `INDEP_IP True`，DHCP DORA，模拟 DNS |
| NanoC6 | compose | 串口 `INDEP_IP True`，DHCP DORA，模拟 DNS |
| Tab5 | live | 串口 `INDEP_IP True`，ESP-Hosted C6 同会话 DHCP DORA、模拟 DNS |
| Atom Lite | compose | 串口 `INDEP_IP True`，DHCP DORA，模拟 DNS |

- CoreS3、Tab5 和 Atom Echo 的原版上传各捕获一次 DHCP DORA。
- CoreS3 API 普通会话与原生 Preview 显式关闭返回 `DISABLED`。工作台控制器经实际 HTTP 服务执行也返回 `DISABLED`。
- Cardputer-ADV 自定义虚拟 WPA2 在组合会话完成 DHCP 和 DNS，首轮未观察到应用 UART 标记，串口验收为 `PARTIAL`。实时程序复跑读回连接、IP 及 DNS。
- CoreS3 Preview 初次复测先把相同固件字节换文件名重新导入。不同 manifest 工件名触发已有的 `uiflow_source_context_conflict`，这次执行保留为失败。使用首次相同文件名和字节重新导入后，独立执行成功并可关闭。 [已有上下文保护](https://github.com/m5agent/m5stack-esp-emulator/blob/4fb930cf9614e41cf50d5263f2f01099e595c0a9/platform/tools/device_service.py#L2625)
- Atom Lite Arduino 默认与关闭两组均打印 `M5.Log.printf non level output`。每组三次，创建到观测标记的墙钟中位数分别为 182 ms 和 180 ms。采样步长 150 ms，差值处于测量分辨率内。默认组无需 UIFlow NVS overlay。

## 可达性

CoreS3 同一会话的 `.test`、`example.com` 和 `uiflow2.m5stack.com` 得到同一个模拟解析地址。默认运行时用本地 IPv4 的 A 回答，AAAA 返回空，ARP 和 ICMP 回答也来自虚拟网络。应用收到了 48 字节 SNTP 回包，服务端模式为 4，发射时间戳非零。向虚拟 DNS 地址、虚拟网关、宿主 HTTP 正控、公开 IPv4 的 TCP 80 以及 UIFlow 云域名的 443 发起连接，均收到 `ECONNRESET`。宿主正控的本地请求返回 HTTP 200，来宾连接未到达监听端。默认模式无 host NAT、无 host forwarding。 [虚拟网络实现](https://github.com/m5agent/esp32sim/blob/6647ee1b0f923af638447b461299b08086451a7a/esp-soc/src/net.rs#L130)

默认配置适用于来宾入网和本地网络协议。HTTP(S)、局域网服务、真实 DNS 和 UIFlow 云业务需要显式出站。当前原生 NAT 路径要求调用方确认 `policy.isolation=trusted-host`，属于已有的完整宿主网络权限。若要保持默认拒绝并支持云业务，需单独提供绑定官方目标域名、地址及端口的原生出站白名单，再验证实际云协议。

## 复现

1. 使用 [Device Service 安装说明](https://github.com/m5agent/m5stack-esp-emulator/blob/874f4d3097c1344cc3b834fe59bc9dcf3182e866/docs/deployment.md) 配置匹配 pin 的原生运行时和 ROM，启动临时实例。
2. 对设备目录指定的原版固件执行 `POST /artifacts` 和 `POST /firmware/import`。核对源文件与归一化 SHA。上传样本直接创建会话。组合样本把下方探针作为 `main.py` 传入 `POST /firmware/uiflow`，绑定返回的固件 ID 和 `uiflow_source_sha256`。Live 使用 `program_mode: "uiflow-live"` 进入同 VM 的 `/program`。
3. 初始请求省略 `network`。负控使用 `network: null`，复查 `GET /sessions/{id}/network`。自定义负控以合成 SSID 和 WPA2 值请求 `mode: "restricted"`。CoreS3 的 TCP 测试分别使用模拟解析地址、默认网关、宿主正控、公开 IPv4 以及云域名。发一个 48 字节 SNTP 客户端请求到虚拟网关 UDP 123。
4. 记录同会话 `/serial`、`/network` 和停止前 `/evidence?include=network,serial`。普通会话用 `DELETE /sessions/{id}?purge=0`，Preview 用获取的 owner epoch 关闭。

```python
import network
import socket
import time

station = network.WLAN(network.STA_IF)
for attempt in range(40):
    if station.isconnected():
        break
    time.sleep_ms(100)
print("INDEP_IP", station.isconnected(), station.ifconfig())
if station.isconnected():
    print("INDEP_DNS", socket.getaddrinfo("independent-wifi-review.test", 80)[0][-1][0])
print("INDEP_DONE")
```

## 验证边界

实际云配对、受信任宿主 NAT、浏览器 WASM、实物设备和主服务部署均为 `NOT RUN`。遗留 `runtime=network` 与 StickS3 原版配网通过源码路径和契约复核，专用固件虚拟运行 `NOT RUN`。未扩大到实现轮 39 款全量复跑。

## 平台与合并门禁

- 独立实例的目录返回 45 款，44 款可创建，42 款宣告默认原生 Wi-Fi。两个故意无效的策略请求分别尝试在 restricted 中加入宿主策略，以及不显式确认 trusted-host 就请求 NAT，均返回 HTTP 409。活动会话归零。 [目录和策略回执](evidence/catalog-policy-summary.json)
- 宿主使用 Python 3.12.14、littlefs-python 0.19.0、Pillow 和 Node 20.20.2。首次全量用 Node 26 执行，四个宿主契约因已移除的 `--experimental-default-type=module` 参数失败。按 CI 的 Node 20 版本复跑，保留首次失败。
- 独立复跑命令如下。GitHub Actions 同时验证同头的 Ubuntu 平台契约和 Linux namespace 网络策略。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm ci --prefix platform/tests
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
PYTHONPATH=platform/tools python3 platform/tools/project_snapshot.py --check
git diff --check origin/main...HEAD
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
gh pr checks 447 --repo m5agent/m5stack-esp-emulator
```

- 平台全量复跑 2,664 项，2,653 项通过、11 项按条件跳过。Node 契约、四项生成/覆盖检查、工作区和分支差异检查均通过。PR scope 通过，新增证据 128561 字节。
- GitHub Actions 修复头的两次 `platform-contracts` 和两次 `network-namespace-policy` 全部成功。 [检查结果](https://github.com/m5agent/m5stack-esp-emulator/pull/447/checks)
- 合并提交为 `f3f88f2e907ffdaf0b03000e45dc894999fb9a53`，第二父提交是已验证的修复头，合并树与该头提交相同。 [合并提交](https://github.com/m5agent/m5stack-esp-emulator/commit/f3f88f2e907ffdaf0b03000e45dc894999fb9a53)
