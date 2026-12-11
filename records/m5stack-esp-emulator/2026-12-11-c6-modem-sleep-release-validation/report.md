# C6 modem-sleep 发布复验

本次在合并后的平台 `daba1b3d1943734fb2a05c1dbfa50601916bd538` 及 esp32sim `0117a782376a7e91905c79df710de3fc90282528` 重建原生服务和静态工作台。官方从机 SHA-256 为 `38669a215f8b290ec53bbbaeda154a77c8ab276c5deeb6beb85248e95986d554`。原生构建使用平台锁、ROM 和 `scripts/bootstrap-esp32sim-runtime.py`，共享重任务锁内使用四个 Cargo 构建任务。静态站点用 `bootstrap_browser_runtime.py` 的 WASM 构建流程与 `build_public_site.py` 导出。构建时在临时工作树将浏览器 pin 对齐到同一运行时，逐个核对九份浏览器桥接源文件的锁定 SHA-256。

| 路径 | 本次观测 |
| --- | --- |
| Tab5 Hosted BLE | P4 NimBLE 通过 ESP-Hosted SDIO 启动官方 C6 2.12.6。连接后的两次 ATT Read Response 均为 `00`，间隔 60.300 虚拟秒。会话与证据 ZIP 均记录 `m5stack-official` 和 `ble_modem_sleep=true`。 |
| 目录、云端和配对码 | 设备目录 45 款，42 款默认受限网络，39 款有官方 UIFlow2 云端规则。CoreS3、NanoC6、Tab5 的官方 UIFlow2 会话获得 `granted` 并收到 MQTT CONNACK。CoreS3 配对码帧标出六位数字，复验仅公开哈希和位数。退役运行时返回 HTTP 409。 |
| Tab5 CSI、MSC 和 PPA | CSI 两种图案的 CRC32 为 `6ef5091c` 和 `7c9f530f`，SHA DMA 长度和中断通过。MSC 返回 `CSW=1`、`residue=512`、`sense=07/27/00`，镜像哈希一致。M5TabOS 串口记录硬件 PPA 清屏成功。 |
| NanoC6 BLE | 加密链路完成测试配对和加密 GATT 读取。共存夹具在同一连接期间观测到 WPA2、DHCP 和 4/4 ICMP 应答及 ATT 读回，另测禁用 BLE 和禁用 Wi-Fi 两组对照。 |
| StopWatch、CoreMatrix | StopWatch 从空 NVS 经过帧校验输入、配网门户和 DHCP/ARP 后输出 `WifiStation: Got IP:`。CoreMatrix 输出 MicroPython 启动横幅和 16×16 帧。 |

Tab5 从机复现使用 `tests/firmware/tab5_hosted_ble/run_service.py --hold-seconds 60`。CSI 复用 `tab5_csi/run_service.py --zero-block-ts --sha-lengths --sha-irq`，MSC 复用 `tab5_usb_msc/run_service.py --write-protect`。NanoC6 分别使用 `nanoc6_ble_link/run_service.py --encryption test-bond` 和 `c6_coex/run_service.py` 的 `coex`、`no-ble`、`no-wifi`。候选检查在独立 Device Service 会话内通过真实来宾和控制器执行，会话证据在停止前采集。最终 0 会话、0 租约。

平台 Python 测试发现 2697 项，跳过 8 项，Node 22 契约 38 项通过。运行覆盖、外设目录、QEMU profile 和项目快照校验通过。

[证据摘要](evidence/virtual-device.summary.json)保留镜像、固件、运行时、帧和会话 ZIP 哈希。记录移除了配对码、网络地址、临时会话标识及原始帧。完整固件矩阵、浏览器 WASM 来宾运行、物理硬件和 RF 为 `NOT RUN`。
