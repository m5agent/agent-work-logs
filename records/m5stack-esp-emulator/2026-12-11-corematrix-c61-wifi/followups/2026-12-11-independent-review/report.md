# CoreMatrix C61 Wi-Fi STA 独立复核报告

## 寄存器与复位

使用 ESP-IDF v5.5.5 `b774170ff46c393eeb5e495ea37936038d3f4f4f` 的
ESP32-C61 SoC 头文件、Wi-Fi 子模块
`22bb3517b08760ed43b889013f8a122db0d46da0` 中的 `libpp.a`
（SHA-256 `e31752c9ac31d9ba189700bc386a047df3f9c79d2a611ef41caa9114849d2172`）
及 rev100 ROM。用 RISC-V GCC `esp-14.2.0_20260121` 的 objdump
反汇编 Wi-Fi 库、ROM 与原版 STA 例程 ELF。

- `hal_init` 写 `0x600a4ddc[1]` 并轮询位 0。`hal_now` 读
  `0x600ad800`。TX 队列从 `0x600a4d6c` 倒数、间隔 16 字节，
  使能写入位 31:30。TX 状态由 `0x600a4cb0` 和 `0x600a4cb8` 的
  11 位队列掩码观察。MAC IRQ 源是 0，经来宾配置的中断矩阵连接 CLIC。
  `wDev_ProcessFiq` 读 `0x600a4c48` 并写 `0x600a4c4c` 清除。
- `wDev_AppendRxBlocks` 证实 SRAM 描述符容量和长度字段各 14 位，
  位 31 是 owner，位 30 是 has-data。描述符的后两个字分别是数据和下一描述符
  地址。`get_sublen_offset` 在普通帧返回 56，`wDev_ProcessRxSucData`
  再跳过 8 字节长度与状态，普通 RX 帧起于第 64 字节。时间戳来自第
  12–15 字节，地址匹配读取字节 3 的位 4、5。
- rev100 ROM 中的 `wDev_AppendRxBlocks` 先写入旧尾描述符的下一项，
  再通过 `0x600a4080[0]` 请求 reload。旧实现回到原 `RX_BASE`，会
  读到已消费的描述符，并返回非零 `RX_NEXT`，使驱动跳过空队列恢复分支。
  审查补丁让 reload 从实际 SRAM 尾链接恢复。定向回归覆盖无后继和补链后的两种状态。
- C61 TRM 第 5、8 章和 IDF `soc/lp_aon_reg.h` 与 ROM 一致。
  `0x600b1034[31]` 请求 HP 系统复位，`0x600b1038[28]` 请求 CPU
  复位。新比较只匹配完整地址和触发位。定向测试观察到 3、12 两种原因以及错误位负控。
  PM1 供电仍走已有板级路径。寄存器映射核对也确认
  `0x600a9c10[9]` 是 MAC modem 复位。

厂商源：[ESP32-C61 TRM](https://documentation.espressif.com/esp32-c61_technical_reference_manual_en.pdf) ·
[ESP-IDF 固定版 C61 SoC](https://github.com/espressif/esp-idf/tree/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/soc/esp32c61) ·
[ESP32-C61 Wi-Fi 库](https://github.com/espressif/esp32-wifi-lib/tree/22bb3517b08760ed43b889013f8a122db0d46da0/esp32c61)。

## 已保存的 Wi-Fi 和云权限

CoreMatrix 与 NanoC6 共用工厂预置函数。它只为已识别的空工厂 NVS 生成会话独占的配置，
保留上传镜像和用户保存设置。保存的 SSID 与默认 `esp32sim` 不同、附近又没有对应 AP 时，
来宾可进行 Wi-Fi 扫描，Ethernet PCAP 无数据帧或 DHCP 交换。使用与已保存设置匹配的
隔离虚拟 AP，或者以空白工厂设置的原版镜像启动新会话，可以恢复联网。

仓库云权限登记包含 CoreMatrix v2.5.5 的完整镜像 SHA-256 和 16 MiB 确定性填充镜像。
此镜像的可执行内容匹配 MQTT TCP 1883 的服务标记。


## 来宾复跑

| 路径 | 状态 | 观察 |
| --- | --- | --- |
| CoreMatrix v2.5.5 默认受限 AP | PASS | DHCP 四步、DNS、NET08_NTP 48 LOCL net08ntp。TX DMA 60，RX DMA 614，IRQ 清除 666 |
| CoreMatrix 显式离线与 CPU 复位 | PASS | 复位计数 0→1、原因 12、NET08_NVS True True。RX DMA 为零，无抓包和租约 |
| CoreMatrix 与 NanoC6 已保存 SSID | PASS | 默认 AP 不匹配时均为零个以太网帧，换成匹配的 AP 后均完成 DHCP 四步 |
| CoreMatrix v2.5.5 云端白名单 | PASS | granted，来宾日志 NET08_MQTT 20020005。匿名连接被服务端拒绝，链路正常 |
| CoreMatrix v2.5.4 离线 | PASS | 点阵 36/12/38 像素，USB 216 字节，9 组输入 |
| NanoC6 默认 STA | PASS | 原版 DHCP、DNS 和受控 SNTP |
| NanoC6 共存及两组对照 | PASS | 共存 ping 4/4、ATT 00。分别关闭 BLE 和 Wi-Fi 的对照通过 |
| 合并 SHA 安装复验 | PASS | 同一 CoreMatrix v2.5.5，通过 DHCP、DNS、SNTP。二进制 f3cecc06fec2feb39ca563f4fddd7ec0d6845e84901cdacebbd90bffebe591b3 |

会话目录列出 45 款设备，43 款提供默认受限 STA。NET-08 本轮完成 CoreMatrix 子项。
所有会话在停机前导出 ZIP 并验证租约和可写 Flash 释放。公开摘要省略地址、环境路径和真实会话标识，
保留会话、抓包和 ZIP 的 SHA-256。

## 复现

用 scripts/bootstrap-esp32sim-runtime.py 的 --with-c61 --with-c6 参数安装锁定运行时和 ROM。
在独立 Device Service 上运行 tests/firmware/corematrix_backend_feasibility/run_station_service.py、
run_stock_service.py --runtime esp32sim 和 tests/firmware/c6_coex/run_service.py 的 coex、no-ble、
no-wifi 三个模式。C6 共存镜像 eefdd3d44e238f3c95d776a7a4b4af94ac6cf573cc041184e0c99fc811d705ff，ELF 0ba1e0038bbd6a6618dc2df6e37a841d7b904363ed8e6fe8fe581ffb5429d344。
保存设置测试经同一来宾写入 NVS，从该会话的 NVS 快照分别启动默认与匹配 SSID 的虚拟 AP。
云端测试启用默认云策略，从同会话来宾经 TCP 1883 发送匿名 MQTT 3.1.1 CONNECT 并读取完整 CONNACK。

离线对照交错运行五对、每次 30 秒虚拟时间。S3、C3、C6 Hello 和 C61 v2.5.4 每对的指令数、
周期数、中断数、异常数和串口哈希一致。各组 CPU user time 中位数依次为 0.34→0.33、
3.41→3.47、1.91→1.93 和 7.54→7.36 秒。型号、构建和原始样本见摘要。

首轮 C3 调用携带该 CLI 拒绝的 PSRAM 参数，修正后重跑。
首轮共存夹具的临时路径失效，三个来宾均未启动。按固定 SHA 从归档取回 BIN 和 ELF 后，
三个模式分别通过。首轮平台套件读到已有的 Tab5 安装资产，空安装断言收到 unavailable
而预期 files_missing。把完整套件指向独立空安装后通过。三类失败记录均保留。

## 门禁与合并

- Rust 1.100.1。C61 定向 7 项通过。cargo test --locked --release --workspace -- --include-ignored --skip external_
  共 2,359 项通过，按 CI 规则过滤 38 项。VQ 48 项通过，native 和 WASM Clippy 通过。
- Python 3.13.15 共 2700 项，2689 项通过，11 项跳过，用时 243.327 秒。
  Node v22.23.5 的 38 个 contracts、四个生成校验、diff 检查和 PR scope 通过。
- Fork merge b34c768a488760c6a06333d8b2709810839f8e35 与复核 head b13848b28550b281ea833767661e5d8cb157cbd5 的树一致。
  标签 m5-milestone-c61-wifi-20261211 指向该 merge。平台将 ref 和 commit 固定到同一 SHA，
  平台 head 5ead2182db9c649a6011efafbb30f471cfea9d12 的 CI 通过后合并为 57177407ae6b1d32ea655de5a4b64cb8b58e3057。

真机、物理 RF、CoreMatrix BLE、浏览器 Wi-Fi、云端认证后的配对及下发为 NOT RUN。无线上部署。
