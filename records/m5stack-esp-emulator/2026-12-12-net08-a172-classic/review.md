# NET-08 A172 与 TimerCamera 独立复核

在隔离的原生 Device Service 上使用虚拟设备验证。Fork [#73](https://github.com/m5agent/esp32sim/pull/73)
以 merge commit `b5a2d1b75479f1c52f79df804f78782b4be37446` 合并并发布标签 `m5-milestone-net08-a172-20261212`。
平台 [#476](https://github.com/m5agent/m5stack-esp-emulator/pull/476) 头为
`14f9c66f66dff85d2786acfc745d32320b3c37b6`，合并为 `fee9e069a9df13602efcca6b628dc8163182f0a7`，运行时锁定到 fork 合并提交。

## 接线和固件来源

Core P4X 的 CLK/CMD/D0–D3 为 G43/G44/G45–48，走 SDMMC 槽位 1。G42 拉低复位，
UserDemo 的板级脉冲为 100 ms，ESP-Hosted 的条件恢复路径另设 3000 ms 等待。
Tab5 的引脚和该板的校准旁路参数仍由原有分支处理。
[官方引脚](https://docs.m5stack.com/en/arduino/corep4x/wifi) ·
[UserDemo 固定配置](https://github.com/m5stack/M5CoreP4X-UserDemo/blob/2bd4c4435ccb2d9deebe5783bf3b4fb3aed80923/sdkconfig.defaults)

激活 ESP-IDF v5.5.5 后运行 `bash scripts/build-corep4x-a172.sh <新输出目录>`，
使用固定的 ESP-Hosted 2.12.9 公开 SDIO 从机和 RISC-V GCC 14.2.0。独立产物 1,025,744 字节，
SHA-256 为 `4f480808ff63260cb2c9c29be98cbdd4877057ef24c8831628ca923f69df3e00`，与锁定文件逐字节一致。
会话和证据的 `image_origin` 均为 `esp-hosted-rebuild`。
UserDemo P4 端使用官方源码的归档构建 `858b1c21…`。
[归档配方](https://github.com/m5agent/m5stack-firmware-archive/blob/383c946/devices/corep4x/esp-idf/user-demo/firmware.json)

## 虚拟设备证据

| 用例 | 结果 | 同会话观察 |
| --- | --- | --- |
| p4x-diagnostic | PASS | 槽位 1 CMD52/53、DHCP 四步、DNS、48 字节 SNTP nonce 应答 |
| p4x-stock | PARTIAL | G42 复位后收到 INIT，扫描 1 个 AP，UserDemo 源码只提供扫描和查看 |
| corep4x-bare | PASS | 省略模块后离线，显式受限网络请求返回 409 |
| p4x-off | PASS | A172 经 SDIO 初始化，显式关闭网络后扫描 0 个 AP |
| tab5-default | PASS | 原有 ESP-Hosted 2.0.13 下完成 DHCP 和 DNS |
| timer-default | PASS | 官方 STA 示例识别 OV3660，完成 DHCP、DNS、SNTP |
| timer-off | PASS | 相机初始化通过，未获 IP，未生成 PCAP |
| timer-saved | PASS | 保存 Flash 冷启动联网，NVS SHA 保持一致 |
| timer-saved-off | PASS | 保存 Flash 冷启动关闭网络，NVS SHA 保持一致 |
| timer-old | FAIL | 旧 SCCB 探测停于 0x01 并报 0x20004，随后复位 |
| timer-rtsp | FAIL | 同样的探测错误后，固件读取空 sensor 指针偏移 0x74 |

独立运行时测试头为 `81ab63e20e31796d953cf60138ef5c5650cf5802`，构建使用平台固定控制补丁。
合并后的运行时另从 `b5a2d1b75479f1c52f79df804f78782b4be37446` 重建，独立 Device Service 回执见同一摘要的 `merged_runtime`。
摘要包含完整固件、运行时、ROM、PCAP、帧与 ZIP SHA-256。首轮两个 UserDemo
手势在 Function 页转场时点击过早。失败 ZIP 保留，重跑先等待 Function 帧再点击。
所有会话先取证据 ZIP，随后以 `purge=0` 停止并释放可变 Flash。
[逐会话摘要](evidence/independent-review-summary.json)

TimerCam v1.2 和 TimerCamRTSP v1.0 只改了 Flash 的应用配置页，启用或关闭网络的测试均可见
旧相机探测问题。I²C trace 显示旧驱动在访问 0x00、0x01 后向 0x01 发送寄存器索引 0x02，
未扫到 OV3660 的 0x3c。新版示例从 0x300a/0x300b 读回 0x36/0x60。
旧控制器与驱动的 NACK、STOP、IRQ 状态差异仍待定位。RTSP 在 0x400d1367 执行
`l32i a8,a10,116` 时 a10 为零，EXCVADDR 为 0x74，故 panic 属于探测失败后的固件错误处理。
平台登记了旧 SCCB 缺口和关闭条件。M5Stick 和 StickT2 的默认 STA 已关，分别等待同板型公开样本。

## 门禁

- Fork `cargo test --release --workspace -- --include-ignored --skip external_` 2,361 通过、38 过滤。VQ 48 通过。Native 与 wasm32 JIT Clippy 通过。
- 平台 CPython 3.12 定向 69 通过，全量 2,702 项中 2,691 通过、11 跳过。Node 22.23.5 契约、runtime coverage、peripheral catalog、QEMU profiles、project snapshot、diff 和 PR scope 通过。远端 #476 CI 通过。
- 真机、RF、A172 厂配镜像、A172 BLE、浏览器来宾及 M5Stick/StickT2 同板 STA 为 NOT RUN。此次只合并，线上部署为 NOT RUN。

[首次实现及复现命令](report.md) · [机器可读结果](review-run.json)
