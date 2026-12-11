# 合并版本的虚拟设备验收

平台 `fa8b7b563f7ff2bf27f0b42907acf8cbfd3a2b60` 包含合并 PR #463、#465、#466 和 #464。采用该提交的运行时锁构建 `8ddc8860e7532a93eb1564809084cd59e281ca47` 与六份固定 ROM。Tab5 C6 资产包括默认 Wi-Fi 2.0.13、官方 BLE 1.4.1 和关闭 BLE modem sleep 的 ESP-Hosted 2.12.6 重建产物。浏览器用同一运行时提交重新导出，清单覆盖 2294 项资产。 [#463](https://github.com/m5agent/m5stack-esp-emulator/pull/463) · [#465](https://github.com/m5agent/m5stack-esp-emulator/pull/465) · [#466](https://github.com/m5agent/m5stack-esp-emulator/pull/466) · [#464](https://github.com/m5agent/m5stack-esp-emulator/pull/464)

| 验收 | 结果 |
| --- | --- |
| Device Service | 45 款设备、42 款默认受限联网、39 款 UIFlow2 白名单。`runtime=qemu` 返回 `409 retired_runtime`，租约保持 0。 |
| CoreS3、NanoC6、Tab5 UIFlow2 | 省略 `network`，来宾 STA 已关联，`cloud_egress=granted`，均收到 MQTT `20020005`。CoreS3 显式 `network: null` 后联网关闭。 |
| CoreS3 `uiflow_startup` | 云模式，核对原版 BIN 与填充后 Flash。来宾帧识别到 Access Code 标签和六位数字。 |
| Tab5 ESP-Hosted BLE | P4/SDIO/C6 路径收到广播和来宾连接回调，读取 GATT `00`。会话披露 `image_origin=esp-hosted-rebuild` 与 `ble_modem_sleep=false`。 |
| Tab5 CSI、SHA | 两个图案各三帧，CRC32 为 `6ef5091c`、`7c9f530f`。首帧 `TT_FC=4` 与 `BLOCK_TS=0`，PSRAM 六组 SHA-256 和 DMA 五组中断回调及摘要匹配。 |
| Tab5 USB MSC | WRITE(10) `CSW=1`，剩余 512 字节，Sense `07/27/00`。复读扇区不变，来宾报告卸载。 |
| M5TabOS 0.9.2、NanoC6 | M5TabOS 原版输出 PPA 硬件清屏成功。NanoC6 原生控制器完成测试配对和加密 GATT 读回。 |
| StopWatch、CoreMatrix | StopWatch Demo Plus V0.6-OPT 从擦除的 NVS 冷启动，六步帧校验输入触发门户和 STA DHCP/ARP，USB 串口输出 `WifiStation: Got IP:`。CoreMatrix 输出 MicroPython 启动横幅并提供显示帧。 |

构建用 `CARGO_BUILD_JOBS=4` 和 `scripts/bootstrap-esp32sim-runtime.py --with-tab5 --tab5-c6-ble-image "$C6_BLE_IMAGE"`。用常规 Device Service API 执行。Tab5 BLE、CSI、MSC 和 NanoC6 分别复用 `tests/firmware/tab5_hosted_ble/run_service.py`、`tab5_csi/run_service.py --zero-block-ts --sha-lengths --sha-irq`、`tab5_usb_msc/run_service.py --write-protect` 和 `nanoc6_ble_link/run_service.py --encryption test-bond`。StopWatch 导航取自 `docs/evidence/2026-12-10-stopwatch-provisioning/summary.json`。先获取会话证据再以 `purge=0` 停止，最终 0 会话、0 租约。

保留两次早期断言失败。CoreS3 首轮误将原始 BIN 与填充后的 Flash 哈希直接比较，当时还未采集帧。StopWatch 首轮在合并串口误将 UART0 与 USB Serial/JTAG 的同一开机行计为两次。修正哈希校验和串口通道后分别重跑。脱敏摘要保留早期结果及证据哈希，移除了访问码、像素、网络地址和原始捕获。

`NOT RUN` 包括实体设备与 RF、98TAB5 键鼠 HID、官方 1.4.1 上的完整 BLE 连接、浏览器 WASM 来宾和全量固件矩阵。浏览器验证覆盖导出资产完整性。

补充宿主检查通过。Python 共 2697 项，2689 项通过、8 项跳过。Node 22 执行 38 个契约脚本，四个生成项校验全部通过。

[逐案证据](evidence/virtual-device.summary.json)
