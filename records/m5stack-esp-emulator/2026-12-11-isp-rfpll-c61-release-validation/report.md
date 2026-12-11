# Tab5 ISP、C6 RFPLL 与 CoreMatrix Wi-Fi发布构建复验

在平台 `57177407ae6b1d32ea655de5a4b64cb8b58e3057` 上，按 `scripts/esp32sim-runtime.lock.json` 固定源码和资产，从干净检出构建 esp32sim `b34c768a488760c6a06333d8b2709810839f8e35`。使用 `scripts/bootstrap-esp32sim-runtime.py` 构建原生与 P4 二进制，并用 `platform/tools/bootstrap_browser_runtime.py` 和 `platform/tools/build_public_site.py` 重新导出站点。发布构建值和镜像 SHA-256 见证据摘要。

隔离 Device Service 的 `21/21` 项通过。候选测试覆盖原有回归与三个新增用例。

- CoreMatrix 官方 UIFlow2 v2.5.5 从默认会话获得 DHCP ACK（1 次），解析 DNS，云出站为 `granted`，MQTT 返回 `20020005`。控制器记录 TX DMA 65、RX DMA 131、IRQ 清除 190。
- Tab5 原版 M5TabOS 0.9.2 经触屏打开 Camera。两组图案的 SC2356 stream-on 后分别完成 144 和 143 帧 CSI DMA。预览的四块亮度顺序与旋转后的注入图案一致。
- NanoC6 共存夹具写入 `0x05200f62` 后首读和 trim 读回均为 `0x04800e62`，同租约 ping 4/4、ATT 读回 `00`。
- 首轮 CoreMatrix 使用原有 uiflow-live 导入路径，云出站已放行但 DHCP ACK 为零。随后沿用原版默认启动和 UART REPL 重新执行。两次验收状态均留档。

复现入口为 CoreMatrix 官方原镜像的默认会话与 UART REPL 联网探针、`tests/firmware/tab5_isp/run_stock.py`、`tests/firmware/c6_coex/run_service.py`。共存用例只对固定镜像开启 MMIO 日志，并从停止前同一租约的证据 ZIP 核对校准寄存器。来宾测试先取证，再以 `purge=0` 停止。收尾时活动会话与租约为 0 / 0。

摘要保留各固件、输入、运行时与证据哈希。宿主路径、访问凭据、会话标识、设备地址及原始日志留在受控本地归档。未运行真机、RF、完整固件矩阵或浏览器来宾。

[虚拟设备证据摘要](evidence/virtual-device.summary.json)
