# #238 esp32sim 同来宾 Wi-Fi 夹具

**PARTIAL · virtual-device validation**。新增的 `review-sta` 数据面通过了重建控制固件。原 issue 的完整验收仍待完成。

## 实现

esp32sim 虚拟 AP 原先使用内建网络或 NAT，Device Service 只给 QEMU 分配 `review-sta` 的夹具接口。候选实现令 esp32sim 已建模 MAC 经过同一条 AP 以太网中继通道连接每会话 Unix socketpair，再复用原 DHCP、DNS、HTTP、TCP、UDP、MQTT 夹具。此模式禁用宿主 NAT。板卡来宾照常使用 ESP-IDF Wi-Fi 驱动和 lwIP。WPA2 负控由 AP 检查 EAPOL 消息 2 的 MIC。服务沿用同一套事件断言和 pcap 判定。

对 esp32sim 增加 AP 侧扫描、认证、关联和握手观察。没有 AP 活动的窗口可报告 `NOT_USED`。扫描但未加入保留 `PARTIAL`。setup 经同一会话的板卡输入路径，记录步骤、串口偏移和可用的帧哈希。独立审查服务以 `esp32sim_review_enabled` 选择公布的运行时，保存任务的恢复绑定跟随实际选择。常驻服务配置没有参与试验。

## 实际控制固件

使用 ESP-IDF v5.5.4 源码重建。对照同一条重建 BIN 在 QEMU 和 esp32sim 的结果，不复用不同镜像的结论。

| 对照 | 固件 SHA-256 | 结果 |
| --- | --- | --- |
| Cardputer ADV 正确 WPA2 | `fab05641b4c808a2451b98c674247c4c05452ee90a76392fba43174a314db917` | 两条路径 9 项断言通过。来宾报告 DNS A、NXDOMAIN、HTTP GET/POST、TCP、UDP、MQTT 成功 |
| Cardputer ADV 错误 WPA2 | `03d522347c1b3a871b9a4a192726a8e7584e5a2b0f3fabd79cb17f86cfa93d19` | 两条路径均 `FAIL / wifi_auth_failed`，未获租约 |
| Cardputer ADV 离线 | `5a655e9f615af52aa727ae7533ded436e1e72dafee93b94759078a747507b003` | 两条路径均 `NOT_USED` |
| StopWatch B 键长按 | `f7e3aec52524257dce72fae78e92be8441b994b3c41989584cb66f597a8e7e2f` | 两条路径均收到长按后发生的 DHCP 和 HTTP 成功结果 |
| StopWatch 同镜像不给输入 | 同上 | esp32sim `NOT_USED`，QEMU `PARTIAL` |

24/24 默认 esp32sim 机型通过各自芯片、Flash 容量匹配的数据面对照。PaperColor 单独通过；Tab5 的 ESP-Hosted 是独立路径，Unit CamS3-5MP 没有本轮对应的目录项。每行归档记录来源、固件、pcap SHA-256、断言与释放结果。执行均为虚拟设备验证。物理 RF、WPA3 和真实 TLS 为 NOT RUN。

## 保存任务

对原批次 11 项分别提交隔离审查服务，采用已保存的固件、内容与验证选项，关闭提交与内容代理以聚焦模拟器。两侧各 10 项进入会话，全部完成并取得 pcap 隔离 PASS。另一项为 StopWatch Demo Plus 的精确预配置快照，要求受管 Linux STA worker，在两个隔离实例均未准入。

| 运行时 | 网络 PASS | 网络 FAIL | 网络 PARTIAL | 网络 NOT_USED |
| --- | ---: | ---: | ---: | ---: |
| QEMU | 0 | 1 | 4 | 5 |
| esp32sim | 3 | 0 | 2 | 5 |

Monster online、Bruce CN 和一份 CardOS-zh 快照在 esp32sim 达到各自夹具断言。对停在 SSID 列表的另一份 CardOS-zh 快照额外发送两次带入网停止条件的 Enter，两条路径均变为 PASS。
同样的额外步骤在 META TV IR 两条路径仍为 PARTIAL。原输入复验和后续探针分别保留。
其余快照仍需应用专用的 Wi-Fi 菜单或保存网络输入。本轮未进行内容代理判定，整项结论可能受交互与内容审查影响。专用 `native_sta_operation` 仍绑定 Linux 命名空间、固定 DNS 地址和专用 HTTP/TCP/UDP 证据合同，未获得 esp32sim 同合同验收。

## 复现与门禁

最终本地候选的 fork 提交为 `7570431fe33b7ccf4fca816a230197d68b700120`，
服务提交为 `dec994c1154cfa6661e87f8a6e7a55ed74ce734e`，运行时二进制 SHA-256
为 `554785342c0b38c6eaf0eecb0830e6bc391bc9c8147490aaf1097c20431004c4`。
在最终构建上复跑 ADV 正控、错误 WPA2、离线与 StopWatch 长按四案，全部符合预期。
较早的逐板矩阵与控制结果各自保留当时的运行时哈希。

CoreS3 15/15、Cardputer ADV 11/11，四款 hello 加 Pocket Tank 的指令计数和串口摘要与基线一致。
原生和 WASM Clippy 通过。Rust 完整 release 套件先因缺少固定 P4 镜像停在 co-simulation。
补齐 CI 固定镜像后单独重跑该二进制，22/22 通过。完整工作区后续测试待重跑。
Python 3.12 全量重试执行 2598 项，2585 通过，11 跳过，两个文档合约未通过。刷新
OpenAPI 审计清单哈希与生成快照后，两项分别复验通过。审查服务单测 368 项通过。

使用项目 `scripts/bootstrap-esp32sim-runtime.py` 的锁定构建与服务补丁。用两个独立 Device Service 实例分别选择 `runtime=esp32sim` 与 `runtime=qemu-wifi`。运行 `tests/network/review_sta_controls/build.sh` 和 `run_matrix.py --runtime <runtime>`。每个对照在停机前取得 ZIP，停机后读取保留 pcap 与收据。保存任务通过隔离审查服务的保存快照复跑接口执行，明确关闭提交。

原始分诊镜像 `f325f02e94da43ba9d70b10b8abcd3b05dbc73292d97f625125509d74f096cc4` 与 `102d7f2f8d193a0e237b91c2d56d2fbb6e390bbfa543b0abee1425c5b6f27781` 未取得，所以本次控制固件不能替代原镜像验收。Tab5 完整回归的预构建触摸固件缺失。固件、pcap、ZIP、会话标识、MAC 和本机路径保留在本地执行证据中。公开归档提供摘要及可公开的哈希与动作。

[#238 分诊报告](../2026-11-30-esp32sim-open-issue-triage/report.md)
