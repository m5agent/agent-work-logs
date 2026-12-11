# NanoC6 共存追踪发布构建复验报告

使用锁定提交、服务补丁、ROM、Tab5 与 Core P4X 协处理器镜像执行 `scripts/bootstrap-esp32sim-runtime.py`。原生 CLI SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`，P4 CLI 为 `8aeb2cc3e4e6c64b8870170aa34456426bfcb30e329dfe1db3af9a3e802b3e01`。同一运行时重新构建 WASM 并经 `platform/tools/build_public_site.py` 导出 2294 个资产。清单 SHA-256 为 `4c5a3c2cc5219339697cd9b2c326a0b3c02beb53eefd2dba03ac994bca65779f`，WASM 为 `5b87e421da63f2e40c9ad8f050f582b319259edecaf485e389c147fc3fc1be90`。Rust 1.100.1 和 Node 22.23.5 构建及测试。

## 候选虚拟设备验证

- 上一发布的 27 项检查与新增 NanoC6 R1 检查均通过。结束时活动会话和租约均为零。各项状态、固件哈希、原始收据哈希见脱敏摘要。
- R1 使用 `tests/firmware/c6_coex/run_service.py`。固件为 `eefdd3d44e238f3c95d776a7a4b4af94ac6cf573cc041184e0c99fc811d705ff`，ELF 为 `0ba1e0038bbd6a6618dc2df6e37a841d7b904363ed8e6fe8fe581ffb5429d344`。同一会话完成 WPA2、DHCP、ICMP 4/4、BLE 连接及 ATT `00` 读响应，无 ATT 错误。Wi-Fi 与 BLE 的进展在会话内交错。证据 ZIP SHA-256 为 `7f92a773e22eb47ee278eadd96a52adf2b99179b246c140dc6ef2d713d01089a`。下载后用 `purge=0` 停止并保留记录。
- StopWatch Demo Plus 固件 `606aac7831cb4ca2bd45fdac40f0755fc918d1c7772caeaafa7965ef72c64bac` 从空 NVS 沿保存的屏幕和触控序列配网。来宾输出 `WifiStation: Got IP:`，并观察到 DHCP、ARP 和最终帧 `96fc712ab124e304d554aec7ec7cfa9401eff5ecb1b2568c204528afdfa7792c`。
- Core P4X A172 回放记录槽位命令 CMD52/CMD53 各 23/95 次，PCAP 记录 DHCP 四步、DNS 应答和 48 字节 SNTP。省略 A172 的 Core P4X 保持离线。TimerCamera 官方 STA 路径取得地址。
- Python 套件 2702 项，跳过 8 项。Node 契约、StopWatch VM 3 项和四个生成契约验证器通过。 快照验证器首轮因调用环境缺失 Pillow 导入而失败，补齐同一候选已校验的依赖路径后复跑通过。



## R2 独立 CLI 对照

在同一发布运行时上执行 `tests/firmware/c6_coex/r2/replay.py` 的 `dual` 和 `wifi-only`。双栈维持 `EXPECTED-FAIL`，丢失末尾两笔 UDP，请求及 RTT 判定仍为失败。Wi-Fi 单路 600/600 并通过判定。固定 ATT 句柄与 BLE 通知纳入双栈检查，结果保存在脱敏摘要。COEX 追踪用于观测，硬件 grant/release 与物理 RF 均未验证。

## NOT RUN

真机、射频、浏览器来宾、其余 R2 模式及完整固件矩阵未执行。本轮端点、会话标识、设备标识和内部路径已脱敏。
