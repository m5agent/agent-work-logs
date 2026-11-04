# ESP-Emulator 记录

| 日期 | 主题 | 结果 | 记录 |
| --- | --- | --- | --- |
| 2026-11-04 | 浏览器UIFlow验证进展检查点 | PARTIAL（首四板、StopWatch修复、body35/Card516；全60 ACTIVE，默认PWR FAIL保留） | [查看](2026-11-04-browser-uiflow-validation-progress/) |
| 2026-10-31 | StackChan 舞蹈 demo 卡顿定位 | PARTIAL（主因是稀疏 SCS 状态采样 + 3D 瞬时跳转；Metal/SwiftShader 与关闭整帧抓取对照；真机 NOT RUN） | [查看](2026-10-31-stackchan-dance-lag-diagnosis/) |
| 2026-10-25 | Core2 8 MiB PSRAM、DRAM1 MMU bank switch 与当前文档收敛 | PASS（virtual-device：QOM 8 MiB、upper-bank `esp_himem` 3/3、普通 4 MiB heap 持续压力 105 MiB、Core2 设备组 6/6、438 tests、28 docs tests + CI；物理 PSRAM/cache、bit-exact controller 与真机 NOT RUN） | [查看](2026-10-25-core2-eight-mib-psram/) |
| 2026-10-24 | Core2 CLI/QOM PSRAM 口径纠正 | PASS（`-m 0` 实际解析为 4 MiB QOM memory + `has_psram=true`；runtime preflight 改按有效 4 MiB；session 快照已暴露 `runtime_memory`；333/333，真机 NOT RUN） | [查看](2026-10-24-qom-resolved-psram-correction/) |
| 2026-10-24 | FirmwareManifest 与 QEMU runtime PSRAM capability 预检 | PASS（333/333；session 创建前按 profile 检查有效 PSRAM，native-controller `-m 0` 返回结构化 `runtime_psram_mismatch`；真机 NOT RUN） | [查看](2026-10-24-runtime-psram-preflight/) |
| 2026-10-24 | 代码/文档当前态重整、Core2 7200 秒行为诊断与长跑证据绑定 | PARTIAL（332/332 PASS；Core2 active-BLE 7200 秒行为诊断通过但 QEMU 运行中被重编，artifact-bound 两小时门禁仍 NOT RUN；真机 NOT RUN） | [查看](2026-10-24-project-work-reconciliation/) |
| 2026-10-23 | Device Service 会话历史、Flash 与缓存存储优化 | PASS（171 项单测；StopWatch 发布版 QEMU virtual-device PASS；精确 StickS3 因共享 QEMU 并发重建 FAIL） | [查看](2026-10-23-storage-retention-controls/) |
| 2026-10-23 | 存储清理与 Device Service 会话历史占用分析 | PASS（删除 46.35 GiB 历史临时输出 + 13.7 GiB 旧 build，净释放 59 GiB；定位整份虚拟 Flash 留存与内容存储重复，retention/GC 未实施） | [查看](2026-10-23-storage-cleanup-session-history/) |
| 2026-10-23 | Nesso N1 单 QEMU 板级外设与 UART1 HCI BLE | PASS（显示/触摸、PI4IOE、电源、BMI270、SX1262、IR、蜂鸣器 + Bumble NUS GATT 同实例；full matrix 65/67 + 两个既有间歇项重跑 PASS；C6 WiFi、RGB 与真机 NOT RUN） | [查看](2026-10-23-nesso-unified-runtime/) |
| 2026-10-23 | NanoC6 单 QEMU 板级外设与 UART1 HCI BLE | PASS（RGB/按键/蓝灯/RMT IR + Bumble NUS GATT 同实例；full matrix 65/67 + 两个既有间歇项重跑 PASS；C6 WiFi、原生 RF 与真机 NOT RUN） | [查看](2026-10-23-nanoc6-board-hci-ble/) |
| 2026-10-23 | 13 设备 38 个热门用户固件批量烧录、运行与模拟器修复 | PARTIAL（24 PASS / 10 PARTIAL / 4 FAIL；S3/C6/Tab5/Core2 路径修复；67-case 65 PASS，2 个失败单跑 PASS；真机 NOT RUN） | [查看](2026-10-23-user-firmware-hot-samples/) |
| 2026-10-23 | Core2 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成显示/触摸/电源/INA3221/IMU/RTC/音频/麦克风/OpenMAC WiFi/HTTP/UART1 BLE；3/3 首轮；真机、公网、RF 与广泛 cache 边界 NOT RUN/PARTIAL） | [查看](2026-10-23-core2-unified-runtime/) |
| 2026-10-23 | StamPLC 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成显示/按键/RGB/继电器/输入/INA226/LM75/RTC/CAN/RS485/蜂鸣器/WiFi/HTTP/UART1 BLE；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-stamplc-unified-runtime/) |
| 2026-10-23 | StackChan 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成显示/触摸/相机/传感器/电源/RTC/双舵机/音频/NFC/IR/WiFi/DHCP/HTTP/UART2 BLE；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-stackchan-unified-runtime/) |
| 2026-10-23 | PaperMono 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 SSD1677/触摸/按键/电源/RTC/IMU/RGB/音频/WiFi/DHCP/HTTP/BLE GATT；NFC/LoRa/mic/SD 同实例、真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-papermono-unified-runtime/) |
| 2026-10-23 | PaperColor 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 Spectra 6/按键/电源/SHT40/音频/WiFi/DHCP/HTTP/BLE GATT；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-papercolor-unified-runtime/) |
| 2026-10-23 | AtomS3R 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 UI/按键/IMU/磁力计/RGB/WiFi/DHCP/HTTP/BLE GATT；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-atoms3r-unified-runtime/) |
| 2026-10-23 | StopWatch 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 UI/触摸/电源/IO 扩展器/IMU/音频/WiFi/DHCP/HTTP/BLE GATT；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-stopwatch-unified-runtime/) |
| 2026-10-23 | Cardputer ADV 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 UI/键盘/IMU/音频/WiFi/DHCP/HTTP/BLE GATT；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-cardputer-adv-unified-runtime/) |
| 2026-10-23 | StickS3 多城市天气 App、公网与 2 分钟交互压测 | PASS（三城市实时天气/动画/A 城市切换/240 采样 0 失败；UIFlow 云 WS 因虚拟 MAC 未注册 FAIL；真机 NOT RUN） | [查看](2026-10-23-sticks3-public-weather-interaction/) |
| 2026-10-23 | CoreS3 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 UI/触摸/电源/IMU/音频/WiFi/DHCP/HTTP/BLE GATT；真机、公网与安全/RF NOT RUN） | [查看](2026-10-23-cores3-unified-runtime/) |
| 2026-10-23 | StickS3 单 QEMU 板级/WiFi/BLE 统一运行时 | PASS（一个 lease 同时完成 UI/按键/IMU/音频/WiFi/DHCP/HTTP/BLE GATT；真机与安全/RF NOT RUN） | [查看](2026-10-23-sticks3-unified-runtime/) |
| 2026-10-23 | Cardputer ADV 公开 Bruce 固件运行验证 | PARTIAL（boot/app/display PASS；LittleFS PARTIAL；WiFi/BLE 与真机 NOT RUN） | [查看](2026-10-23-cardputer-bruce-runtime/) |
| 2026-10-23 | ESP32-C6 公开固件 QIO 与 PHY 启动链修复 | PARTIAL（NanoC6/Nesso 越过 QIO/flash/PHY assert；现有 UIFlow 回归 PASS；应用网络/真机 NOT RUN） | [查看](2026-10-23-c6-public-firmware-qio-phy/) |
| 2026-10-23 | 热门公开固件 Device Service 运行矩阵 | PARTIAL（Core2/CoreS3 UI PASS；StickS3 PARTIAL；NanoC6/Nesso C6 flash init FAIL；真机 NOT RUN） | [查看](2026-10-23-public-firmware-runtime-matrix/) |
| 2026-10-23 | Core2 HCI GATT Device Service 与公开固件 intake | PASS（同实例 GATT/serial/frame/QOM/evidence；公开固件下载与静态分析 6/6；运行/真机 NOT RUN） | [查看](2026-10-23-core2-hci-service-public-firmware/) |
| 2026-10-23 | Core2 HCI-UART BLE GATT 双向数据面 | PASS（外部 scan/connect/NUS subscribe/write/notify 5/5；原生 BT 射频与真机 NOT RUN） | [查看](2026-10-23-core2-hci-uart-ble-gatt/) |
| 2026-10-23 | Core2 classic ESP32 BLE controller and advertising bootstrap | PARTIAL（BLE active/config/advertise PASS 3/3；service PASS；外部 peer/GATT/真机 NOT RUN） | [查看](2026-10-23-core2-ble-controller-advertising/) |
| 2026-10-22 | Core2 experimental WiFi through Device Service | PASS（同实例 scan/DHCP/HTTP/frame/QOM；124/124；BLE/真机 NOT RUN） | [查看](2026-10-22-core2-qemu-wifi-device-service/) |
| 2026-10-22 | Core2 OpenMAC stock WiFi 扫描 bring-up | PARTIAL（QEMU 9.2.2 可选补丁；stock UIFlow2 scan 4/4 PASS；DHCP/IP/BLE/真机 NOT RUN） | [查看](2026-10-22-core2-openmac-wifi-scan/) |
| 2026-10-22 | 公开社区固件通用下载与静态 intake | PASS（下载/静态分析；CSI 有效、Open WiFi Scanner CDN 404；运行/真机 NOT RUN） | [查看](2026-10-22-public-firmware-intake/) |
| 2026-10-22 | Cardputer ADV 公开固件板级/radio lane 分裂 | PARTIAL（I2C 透传 PASS；`esp-emu` board 146 与 QEMU board 14；同实例 WiFi/BLE 与真机 NOT RUN） | [查看](2026-10-22-cardputer-adv-board-vs-radio-lane/) |
| 2026-10-22 | 网络里程碑全量外设/UI 回归 | PASS（67/67；11 台 S3/C6 validated；真机 NOT RUN） | [查看](2026-10-22-network-rollout-full-matrix/) |
| 2026-10-22 | 剩余 S3 UIFlow2 同实例 WiFi/BLE 验证 | PASS（StackChan/PaperColor/PaperMono/StamPLC 各 5/5；11 台设备 validated；真机 NOT RUN） | [查看](2026-10-22-remaining-s3-uiflow2-wifi-ble/) |
| 2026-10-22 | AtomS3R UIFlow2 同实例 WiFi/BLE 验证 | PASS（UART-REPL 测试构建 WiFi+BLE 5/5；Device Service 复现；真机 NOT RUN） | [查看](2026-10-22-atoms3r-uiflow2-wifi-ble/) |
| 2026-10-22 | Cardputer ADV UIFlow2 同实例 WiFi/BLE 验证 | PASS（UART-REPL 测试构建 WiFi+BLE 5/5；Device Service 复现；真机 NOT RUN） | [查看](2026-10-22-cardputer-adv-uiflow2-wifi-ble/) |
| 2026-10-22 | StopWatch UIFlow2 同实例 WiFi/BLE 验证 | PASS（UART-REPL 测试构建 WiFi+BLE 5/5；Device Service 复现；真机 NOT RUN） | [查看](2026-10-22-stopwatch-uiflow2-wifi-ble/) |
| 2026-10-22 | CoreS3 UIFlow2 同实例 WiFi/BLE 验证 | PASS（UART-REPL 测试构建 WiFi+BLE 5/5；Device Service 复现；真机 NOT RUN） | [查看](2026-10-22-cores3-uiflow2-wifi-ble/) |
| 2026-10-22 | ESP32-S3 官方 UIFlow2 网络前置阻塞实测 | PARTIAL（5 台设备均为 board-init-blocked；WiFi/BLE 与真机 NOT RUN） | [查看](2026-10-22-s3-network-blocker-sweep/) |
| 2026-10-22 | Device Service 设备级网络状态契约 | PASS（三台 validated、三台板级阻塞、Core2/Tab5 不支持；真机 NOT RUN） | [查看](2026-10-22-network-device-status/) |
| 2026-10-22 | UIFlow2 StickS3 WiFi/BLE 探针与热门固件边界 | PASS（StickS3 WiFi+BLE 5/5；Cardputer ADV/AtomS3R 板级边界已记录；真机 NOT RUN） | [查看](2026-10-22-uiflow2-s3-network-probe/) |
| 2026-10-22 | ESP32-C6 UIFlow2 WiFi/BLE 数据面 | PASS（NanoC6/Nesso N1 同实例 WiFi+BLE；Device Service 复现；真机 NOT RUN） | [查看](2026-10-22-c6-uiflow2-wifi-ble/) |
| 2026-10-22 | 用户与社区固件烧录及按键回归 | PARTIAL（7/7 烧录启动 PASS；3 款按键画面变化；真机 NOT RUN） | [查看](2026-10-22-user-firmware-input-matrix/) |
| 2026-10-22 | QEMU GigaDevice QIO 启动断言修复 | PASS（根因定位、补丁、重建与两款固件复测通过；真机 NOT RUN） | [查看](2026-10-22-gigadevice-qio-startup-assert/) |
| 2026-10-22 | M5Burner 热门固件虚拟烧录抽样 | PARTIAL（7/7 虚拟烧录 PASS；2 个有效首帧，其余启动/应用证据不足；真机 NOT RUN） | [查看](2026-10-22-popular-firmware-flash-validation/) |
| 2026-10-22 | Core2 OpenETH 数据面与 stock WiFi/BLE 失败基线 | PARTIAL（OpenETH DHCP/1 MiB HTTP PASS；stock WiFi/BLE 在缺失 MMIO 处 FAIL；真机 NOT RUN） | [查看](2026-10-22-core2-network-baseline/) |
| 2026-10-22 | 未知固件网络默认隔离与 Device Service 接入 | PASS（generic-observe 实际使用 restricted backend；101 项平台测试 PASS；真机 NOT RUN） | [查看](2026-10-22-generic-network-restriction/) |
| 2026-10-22 | Device Service 网络/BLE 租约与热门设备验证 | PASS（S3/C6、同实例 WiFi+BLE、DNS/UDP、通用陌生固件观察通过；真机 NOT RUN） | [查看](2026-10-22-device-service-network-sessions/) |
| 2026-10-22 | StickS3 WiFi/TCP 与 BLE 模拟 lane | PARTIAL（WiFi/DHCP/HTTP 与 BLE GATT 独立 PASS；同实例 WiFi+BLE PARTIAL，真机与 Device Service NOT RUN） | [查看](2026-10-22-network-ble-lane/) |
| 2026-10-22 | MotoNav StopWatch 模拟器启动与显示路径硬化 | PASS（模拟器 UI、reference 与 StopWatch 6/6 PASS；真机完整功能 NOT RUN） | [查看](2026-10-22-motonav-simulator-path-hardening/) |
| 2026-10-22 | README 参考项目栏恢复 | PASS（从精简前历史完整恢复，文档链接检查通过） | [查看](2026-10-22-readme-reference-projects/) |
| 2026-10-22 | Live Sessions 帧率、实体按键与拖拽稳定性 | PASS（8 FPS 预览、A/B/PWR 输入、滚动稳定；真机 NOT RUN） | [查看](2026-10-22-live-frame-interaction-fixes/) |
| 2026-10-22 | 虚拟设备会话历史与功能测试路由修复 | PASS（历史/末帧/设备态跨重启恢复；真机 NOT RUN） | [查看](2026-10-22-session-history-routing/) |
| 2026-10-22 | CoreS3 three.js 专用外壳优化 | PARTIAL（官方尺寸/3D 外形/真实帧/触摸/电源键 PASS；真机与全量矩阵 NOT RUN） | [查看](2026-10-22-cores3-three-shell/) |
| 2026-10-22 | Live Sessions 3D 设备预览与 StickS3 运行态 | PARTIAL（实时/历史画面、3D 增量更新、按键注入、设备态持久化 PASS；其他设备探针、真机与全量矩阵 NOT RUN） | [查看](2026-10-22-live-session-3d-device-state/) |
| 2026-10-22 | StickS3 three.js 外壳复用与接入 | PARTIAL（浏览器/UI/显示与输入桥 PASS；同实例 QEMU 页面送帧、真机与全量矩阵 NOT RUN） | [查看](2026-10-22-sticks3-three-renderer/) |
| 2026-10-22 | CoreS3 UIFlow2 调色板/透明 PNG 图像条纹 | PARTIAL（reference 与上传固件一致；panel/screendump 逐像素一致；RGBA PNG 最小复现；真机与修复未覆盖） | [查看](2026-10-22-cores3-image-rendering/) |
| 2026-10-22 | 高难度设备拟真建模 Backlog | REVIEW（仅 StopWatch 接近参考；其余 13 台待专业 Agent） | [查看](2026-10-22-device-visual-fidelity-backlog/) |
| 2026-10-22 | 虚拟设备租用服务 API | PARTIAL（13 台可创建；readiness/QOM/flash/历史画面硬化；M4 实测 12 台默认容量，真机与混合负载未覆盖） | [查看](2026-10-22-device-service-api/) |
| 2026-10-22 | 通用固件审查与模拟主机服务架构 | REVIEW（固件范围/实例池/预烧录方案；服务 API 已另有实现记录） | [查看](2026-10-22-generic-firmware-service-architecture/) |
| 2026-10-22 | Tab5 虚拟烧录能力与 WiFi 网络模拟方案 | PARTIAL（Tab5 烧录/启动 PASS；联网与动态外设 NOT RUN；真机未验证） | [查看](2026-10-22-tab5-flash-and-network-plan/) |
| 2026-10-22 | 设备本机外设覆盖、运行中状态跃迁与 RTC 直连 | PARTIAL（历史全量 67/272 PASS；最新定向 7/38 PASS、平台 49/49 PASS；最新全量 NOT RUN，真机与 Tab5 P4 后端未覆盖） | [查看](2026-10-22-device-local-peripheral-coverage/) |
| 2026-10-21 | Cardputer-ADV 共享 SPI、ST25R3916 NFC 与 CC1101 Cap | PARTIAL（外设 59 PASS / 设备 13 PASS；真机未覆盖） | [查看](2026-10-21-shared-spi-nfc-cc1101/) |
| 2026-10-21 | Nesso IMU/LoRa 与 Cardputer IMU 数据面 | PARTIAL（外设 57 PASS / 设备 13 PASS；C6 蜂鸣器与真机未覆盖） | [查看](2026-10-21-nesso-imu-lora-cardputer-imu/) |
| 2026-10-21 | ESP32-C6 RMT 红外数据面闭环 | PARTIAL（NanoC6/Nesso IR PASS；C6 RX、LEDC 蜂鸣器、真机未覆盖） | [查看](2026-10-21-c6-rmt-ir/) |
| 2026-10-21 | 53 项外设矩阵与剩余设备契约 | PARTIAL（53 PASS / 设备 13 PASS；9 个 planned 与真机未覆盖） | [查看](2026-10-21-full-53-device-contract/) |
| 2026-10-21 | 跨设备 IR / 摄像头 / RGB 补测 | PARTIAL（新增 5 PASS；真机、C6 RMT、Nesso 音频/IR、Tab5、CardputerZero 未覆盖） | [查看](2026-10-21-cross-device-ir-camera-rgb/) |
| 2026-10-21 | PMIC 最终回归与目录拆分 | PARTIAL（48 PASS / 设备 13 PASS；真机与 4 个 planned 高带宽/SPI 项未覆盖） | [查看](2026-10-21-final-pmic-catalog-regression/) |
| 2026-10-21 | AXP192 / Core2 legacy 兼容路径闭环 | PARTIAL（AXP192 与 Core2 回归 PASS；真机及 NFC/Tab5 高带宽路径未覆盖） | [查看](2026-10-21-axp192-core2-compatibility/) |
| 2026-10-21 | M5PM1 完整寄存器模型闭环 | PARTIAL（M5PM1 与电源回归 PASS；真机及 AXP192/NFC/Tab5 高带宽路径未覆盖） | [查看](2026-10-21-m5pm1-register-closure/) |
| 2026-10-21 | IO 扩展器与 Nesso 电源外设闭环 | PARTIAL（46 PASS；真机及 PMIC/NFC/Tab5 高带宽路径未覆盖） | [查看](2026-10-21-io-expander-power-register-closure/) |
| 2026-10-21 | StamPLC CAN/RS485/蜂鸣器与传感器闭环 | PARTIAL（41 PASS；真机及 USB/Tab5 高带宽路径未覆盖） | [查看](2026-10-21-stamplc-can-rs485-buzzer-sensor-closure/) |
| 2026-10-21 | Core2 v1.1 音频与 INA3221 闭环 | PARTIAL（36 PASS；真机及 CAN/RS485/USB/Tab5 高带宽路径未覆盖） | [查看](2026-10-21-core2-v11-audio-ina3221-closure/) |
| 2026-10-21 | 音频、SPI SD、舵机与传感器数据面闭环 | PARTIAL（33 PASS；真机及 USB/CAN/Tab5 高带宽路径未覆盖） | [查看](2026-10-21-audio-spi-sd-servo-sensor-closure/) |
| 2026-10-21 | 外设控制器与数据面闭环（IMU/磁力计/INA226/摄像头） | PARTIAL（5 PASS，1 PARTIAL；音频/IR/SD/USB/RF 未闭环） | [查看](2026-10-21-peripheral-data-path-closure/) |
| 2026-10-21 | StickS3/CoreS3 UIFlow2 外设 API 探测 | PARTIAL（按键/触摸/电源/RTC PASS，IMU/磁力计/相机帧 PARTIAL） | [查看](2026-10-21-uiflow2-peripheral-api-probe/) |
| 2026-10-21 | Core2 QEMU ROM esptool 虚拟烧录 | PASS（13 PASS，全部 ESP32 emulator-backed esptool） | [查看](2026-10-21-core2-qemu-esptool-virtual-flash/) |
| 2026-10-21 | Tab5 ESP32-P4 UIFlow2 虚拟主机 | PASS（13 PASS，CardputerZero EXCLUDED） | [查看](2026-10-21-tab5-p4-virtual-host/) |
| 2026-10-20 | UIFlow2 esptool 虚拟烧录链路 | PARTIAL（11 台 esptool PASS，Core2 host-image，Tab5 BLOCKED） | [查看](2026-10-20-uiflow2-esptool-virtual-flash/) |
| 2026-10-20 | 全量 UIFlow2 虚拟主机矩阵 | PARTIAL（12 PASS，Tab5/CardputerZero BLOCKED） | [查看](2026-10-20-full-uiflow2-virtual-host-matrix/) |
| 2026-10-20 | 多主控 QEMU/UIFlow2 虚拟主机扩展 | PARTIAL（9 台 S3 PASS，Core2/C6/P4 未完成） | [查看](2026-10-20-multiboard-qemu-uiflow2/) |
| 2026-10-20 | C6/Core2 QEMU 虚拟主机适配 | PARTIAL（Core2/NanoC6 PASS，Nesso PARTIAL，Tab5 未运行） | [查看](2026-10-20-c6-core2-qemu-uiflow2/) |
