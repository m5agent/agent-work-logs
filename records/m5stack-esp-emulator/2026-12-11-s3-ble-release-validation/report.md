# ESP32-S3 BLE 发布构建复验

从合并平台 `bba5fab3229269fce53ef368759bfcb3a7148b42` 和锁定运行时 `0a4a25b7161719c38fbcd5bd8e289bd8c8b24928` 重建原生程序。原生构建使用 `scripts/bootstrap-esp32sim-runtime.py` 校验 ROM、服务补丁和三套 Tab5 C6 从机镜像。使用四个 Cargo 构建任务串行通过共享锁。浏览器静态导出在 Node 22 环境中由 `bootstrap_browser_runtime.py` 和 `build_public_site.py` 完成。临时构建源将浏览器 pin 对齐到原生运行时，并验证九份浏览器桥接文件的原始 SHA-256。站点清单包含 2294 项资产。

| 路径 | 同会话观测 |
| --- | --- |
| CoreS3 NimBLE | 通过原生 S3 控制器广播、连接、GATT 数据读取并重新广播。收到 `Hello World says Neil`。 |
| StickS3 AirMouseS3 v1.0 | 浏览 HID 服务，CCCD 写响应为 ATT `13`。按键前零通知，BtnA 按下及松开分别收到 `01000000` 和 `00000000`，断开后重新广播。 |
| 设备目录和 API | 45 款设备，42 款默认受限网络，39 款允许官方 UIFlow2 云出站。CoreS3 和 StickS3 公开 `native-s3` 准入。退役请求 `runtime=qemu` 返回 409。 |
| 官方 UIFlow2 | CoreS3、NanoC6、Tab5 三台均获得 `granted` 并收到 MQTT CONNACK。CoreS3 启动帧与六位 Access Code 提示通过。 |
| Tab5 Hosted BLE | 官方 C6 2.12.6 使用 modem-sleep。在同一虚拟连接中的两次 ATT 读取都得到 `00`，间隔 60.270 虚拟秒。 |
| Tab5 CSI、MSC、PPA | 两个 CSI CRC32 为 `6ef5091c` 和 `7c9f530f`。MSC 夹具通过写保护及镜像一致性，M5TabOS 串口确认 PPA 清屏。 |
| NanoC6 | 加密 GATT 读取通过。共存验证含同链路 Wi-Fi、DHCP、ICMP 与 ATT，以及分别禁用 BLE 和 Wi-Fi 的对照。 |
| StopWatch、CoreMatrix | StopWatch 从出厂空 NVS 经过帧校验输入和门户提交得到 `WifiStation: Got IP:`。CoreMatrix 启动 MicroPython 并输出 16×16 帧。 |

首轮 Access Code 取证因缺少本地 OCR 可执行文件失败。用同一 Swift 源重新构建助手后，复跑同一固件与检查条件，通过画面取证。首轮失败单独保留了回执哈希。ESP-Hosted 的许可文件取自锁定归档，C6 从机镜像的哈希通过复核。

[两条 S3 来宾复现命令](https://github.com/m5agent/m5stack-esp-emulator/blob/bba5fab3229269fce53ef368759bfcb3a7148b42/tests/firmware/s3_ble_link/README.md)。其它候选按平台固定的 `tab5_hosted_ble`、`tab5_csi`、`tab5_usb_msc`、`nanoc6_ble_link`、`c6_coex` 服务跑法复验。已在停止来宾前采集证据 ZIP，候选结束后活动会话和租约均为 0。四个目录/配置校验器通过。静态导出通过资产清单及 HTTP 字节校验。

[证据摘要](evidence/virtual-device.summary.json)记录原始回执的哈希和字节数，保留固件、帧、串口和取证 ZIP 的哈希，省略现场网络地址、连接标识及 Access Code 内容。物理硬件、RF、S3 配对、S3 加密 ATT、IMU、浏览器 WASM 来宾执行及完整固件矩阵为 `NOT RUN`。
