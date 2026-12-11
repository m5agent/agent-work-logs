# NET-08 发布构建复验报告

从平台 fee9e069a9df13602efcca6b628dc8163182f0a7 构建 esp32sim 原生 CLI 与 P4 CLI，重新导出同一锁定版本的浏览器站点。原生二进制 SHA-256 为 e57bc8acea7dae26d318e3c0f992cda7b46d91114f25d834ce1a1d9c2989b89e，P4 为 50025164c41660187e28df9b4a21aa87ebf63f0c5472b25b8eadda83fb4e6d3b。导出清单摘要为 164dcaef76a176e5f577091b070ccf5d863b5e5a9b6f0e2cc2d575c0d04f3d3b，含 2294 个资产。WASM SHA-256 为 70d7b4fe5e6167e181b85d514247c610df7955282a5e89d21b1fb60e929c1d8a。

## 构建与执行

- scripts/bootstrap-esp32sim-runtime.py 使用锁定运行时和 ROM，通过 --corep4x-a172-image 安装 A172，并保留锁定的 Tab5 2.0.13、2.12.6 和 1.4.1 协处理器镜像。
- 通过候选 Device Service 导入固定镜像，按设备创建会话，导出证据后用 purge=0 停止。候选结束时活动会话与租约均为零。
- 平台 Python 套件共 2702 项，跳过 8 项，其余通过。Node 22 契约及四项验证器通过。
- 复验前的候选结果为 FAIL，涉及 corep4x_a172_wifi、corep4x_without_a172_offline。原始收据 SHA-256 为 280156c3d9187eebc4e99f82b9eddfa1a397e6d7813bb7face75c4e45c0acd12。
- 首轮采集脚本遇到独立 USB 串口的 409 serial_channel_unavailable 时提前结束两项 P4X 检查。保留首轮结果，再使用主串口和相同固件完成两项复验。
## 虚拟设备证据

| 会话 | 结果与证据 |
| --- | --- |
| Core P4X 与 A172 | 固件 ad8a1f349bf71dc781fcf23de5dc58d5ee0a2021a93ebd7133e40f6a637561b9。通过 runtime_variant="a172" 选择模块，槽位 1 的 CMD52/CMD53 成功 23/95 次。PCAP 证实 DHCP 四步、固定域名 DNS 问答和 48 字节 SNTP 往返。来宾打印 NET08 SNTP LOCL nonce verified 48。 |
| Core P4X 省略 A172 | 原版 UserDemo 固件 858b1c2194a9be201731c141ce87f4887149affef36b343cbc9761fddb278970。无协处理器、会话网络配置和 PCAP。显式请求受限网络返回 409 network_not_supported。 |
| TimerCamera 默认 STA | 固件 b908b0cbe83deaf916a88f9a4343a9fe5ec90e642da8dbf3e04138d82270140f。省略网络字段后，串口记录 Camera Init Success、Connected to esp32sim 和 IP address。PCAP 证实 DHCP 四步、DNS 问答和 SNTP 往返。 |

A172 协处理器是 ESP-Hosted 2.12.9 重建镜像，image_origin 为 esp-hosted-rebuild，SHA-256 为 4f480808ff63260cb2c9c29be98cbdd4877057ef24c8831628ca923f69df3e00。目录回读共 45 台设备，41 台默认受限联网，40 台具备官方 UIFlow2 固件出站白名单资格。M5Stick、StickT2 与未选模块的 Core P4X 默认离线。

## NOT RUN

- 物理硬件与射频测量
- 浏览器 WASM 来宾执行
- 完整固件矩阵
- A172 原配镜像与 BLE
- M5Stick 和 StickT2 同板型 STA
- TimerCamera 旧版 SCCB 兼容性
- ADV 的 ENV III、ToF4M 与 CardKB 新会话

脱敏摘要记录原始证据的 SHA-256 和字节数。内部路径、网络地址及会话标识已省略。
