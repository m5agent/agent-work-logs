# 问题与复现

在带浏览器导出的原生 Device Service 工作台，选择 Chain Captain、原版 UIFlow2 v2.5.5、
自动模式、开始运行。基线 `8625f05d` 的服务目录返回 `default_station: restricted`
并公告 UIFlow2 allowlist。原 UI 先命中 `prefersBrowserReference()`，启动本地
esp32sim-WASM，地址同源且服务已连接时仍未创建以下 API 的原生租约。

| 路径 | 显示及网络证据 |
| --- | --- |
| 基线 自动（FAIL） | 240×240 帧显示 Wi-Fi Offline、Service Offline，无 Access Code、原生租约 0 |
| 基线 显式服务（PASS） | 同一固件显示 Wi-Fi Connected、Service Online、收到六位 Access Code。控制器关联成功，DHCP ACK 1、DNS 应答 2、SNTP 应答 1 |
| 候选 自动（PASS） | 选择相同官方固件，经镜像原路径创建原生租约，读回 allowlist granted、关联成功、DHCP ACK 1、DNS 应答 2、SNTP 应答 1。240×240 帧显示 Wi-Fi Connected、Service Online 和六位 Access Code |
| 关闭网络（PASS） | 显式 `network: null` 读回 disabled，运行时模式 offline，收发帧均为 0 |

第一份串口探针缺 `expected_execution_id`，被服务返回 400。首次补齐后，Captain 探针提前
读取状态时得到未分配 IP，随后扫描、DNS 和 MQTT 已成功。此类探针通过 `uiflow-live` 复用
相同官方原件，采用单独会话。原版镜像的 Service Online 和配对码来自工作台同一原生会话。
匿名 MQTT CONNACK `20020005` 证明已到达 broker，六位配对码取自官方应用。

# 改动

自动模式中，当已连接的服务为该机型公告默认虚拟 STA，使用原有 SHA-256 固定的官方
UIFlow2 参考镜像启动服务租约。用户可关闭虚拟 Wi-Fi。显式浏览器运行及浏览器专项例程
保持原有行为。浏览器 UI 提示原版 UIFlow2 默认配网需要原生服务。

AtomU 的浏览器默认镜像是 M5Burner v0.1，实际来宾应用标为 MicroPython V2.5.4。
旧服务运行同一镜像时完成 DHCP，云策略返回 `denied: unrecognized_image`。新登记绑定
官方下载与补齐后的完整镜像摘要，实际编译只匹配 MQTT 1883，执行区的测量仍由原流程完成。
候选原版会话关联、DHCP、DNS、SNTP 与授权均通过。单独实时编程探针完成来宾 DNS
解析并从 broker 收到 CONNACK。

# 验证方式

1. 在自有端口启动两份 Device Service，使用隔离状态和独立访问凭据。浏览器导出保留
   已验证的 WASM 和 ROM，仅替换修改过的工作台资产并更新其 manifest。
2. 用 `GET /api/v1/devices` 检查网络能力。关闭默认网络的对照使用 `POST /api/v1/sessions`
   的 `network: null`。通过运行界面测试原版启动，`GET /api/v1/sessions` 区分本地浏览器和原生租约。
3. 原生会话读取 `GET /api/v1/sessions/{id}/network`、`/serial`、`/frame.png?max_age_ms=0`。
   使用 `GET /api/v1/sessions/{id}/qom?path=/machine/soc/wifi&property=dhcp_acks`
   等读回控制器关联和 DHCP、DNS、SNTP 计数。固定镜像、CPU 和固件哈希在 JSON 中随会话归档。
4. 分开创建 `uiflow-live` 会话，通过 `/program` 执行
   `WLAN.scan()`、`WLAN.isconnected()`、`WLAN.ifconfig()`、`socket.getaddrinfo()`
   和匿名 MQTT 探针。串口摘要隐去模拟 IPv4。原版 UIFlow2 的配对码未公开。
5. 获取 evidence ZIP 后以 `DELETE /api/v1/sessions/{id}?purge=0` 停止；核实已停止和未保留可写 Flash。

基线和候选的本机原生运行时提交为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。
精确身份、对照和失败状态见 [验证摘要](evidence/summary.json)。

# 其余 44 项审计

目录计数为 45 台，41 台公告默认受限 STA，40 台公告 UIFlow2 云白名单。
Chain Captain 与其余 10 台的默认原版 UIFlow2 共用本次路由修复。
“目录”代表源码、导出参考和服务能力盘点；未重跑的设备没有本轮来宾结论。

| 设备 | 默认 STA | 公告云授权 | 浏览器默认 | 自动修复 | 本轮 |
| --- | --- | --- | --- | --- | --- |
| `atom-echo` | 是 | 是 | 上传镜像 | — | 目录 |
| `atom-echos3r` | 是 | 是 | 原版 UIFlow2 | 是 | 目录 |
| `atom-lite` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `atom-matrix` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `atom-matrix-v11` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `atoms3` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `atoms3-lite` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `atoms3r` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `atoms3r-cam` | 是 | 是 | 原版 UIFlow2 | 是 | 目录 |
| `atoms3r-m12` | 是 | 是 | 原版 UIFlow2 | 是 | 目录 |
| `atoms3u` | 是 | 是 | 原版 UIFlow2 | 是 | 目录 |
| `atomu` | 是 | 是 | 原版 UIFlow2 | 是 | 原版 Auto、DHCP、DNS、SNTP PASS；独立 MQTT 探针 PASS |
| `basic-v27` | 是 | 是 | 原版 UIFlow2 | 是 | 原版 native STA、DHCP、DNS、SNTP PASS |
| `cardputer` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `cardputer-adv` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `cardputer-zero` | — | — | — | — | 目录；独立 Linux 目标 |
| `core2` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `corematrix` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `corep4x` | — | — | 例程或组合镜像 | — | 目录；STA 需 A172 变体，默认参考是触屏例程 |
| `cores3` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `dial` | 是 | 是 | 原版 UIFlow2 | 是 | 目录 |
| `fire-v26` | 是 | 是 | — | — | 目录 |
| `m5go-v26` | 是 | 是 | — | — | 目录 |
| `m5paper` | 是 | 是 | — | — | 目录 |
| `m5stick` | — | — | 上传镜像 | — | 目录；默认 STA 关闭 |
| `nanoc6` | 是 | 是 | 原版 UIFlow2 | 是 | 原版 native STA、DHCP、DNS、SNTP PASS |
| `nesso-n1` | 是 | 是 | 原版 UIFlow2 | 是 | 目录 |
| `papercolor` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `paperdiy` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `papermono` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `papers3` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stackchan` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stamplc` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stickc` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stickc-plus` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stickc-plus-se` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stickc-plus2` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `sticks3` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `stickt2` | — | — | 上传镜像 | — | 目录；默认 STA 关闭 |
| `stopwatch` | 是 | 是 | 例程或组合镜像 | — | 目录 |
| `tab5` | 是 | 是 | 原版 UIFlow2 | 是 | 原版原生帧显示虚拟 AP 与 Access Code；S3 的 DHCP 计数探针不适用 |
| `timercamera` | 是 | — | — | — | 目录；STA 可用，无匹配 UIFlow2 参考 |
| `tough` | 是 | 是 | — | — | 目录 |
| `unit-c6l` | 是 | 是 | — | — | 目录 |

Tab5 首轮使用 S3 的 QOM 路径读取 DHCP，返回 404 并触发采集断言。
同一租约保存的原版帧显示虚拟 AP 与六位 Access Code，云授权为 granted。该轮未采得逐阶段 DHCP 计数。

# 检查结果与限制

- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`：PASS，执行 2702 项，跳过 10 项。
- `npm run --prefix platform/tests test:contracts`（Node 22.23.5）：PASS。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check`：RUNTIME_COVERAGE_OK, PERIPHERAL_CATALOG_OK, QEMU_PROFILES_OK, PROJECT_SNAPSHOT_OK。
- NOT RUN：物理硬件、账号绑定、云端运行用户程序、未抽测板型的新来宾运行、线上部署。原版会话未修改串口脚本，串口 IPv4 与匿名 MQTT 证据来自独立 `uiflow-live`。
- `git diff --check` 与 `check_pr_scope.py --base origin/main --head HEAD`：PASS。证据 42,140 字节。
- 复测串口：`CAPTAIN_SCAN 1 True`、`CAPTAIN_WIFI True [guest IPv4 allocated]`、`CAPTAIN_MQTT_REPLY 20020005`。
