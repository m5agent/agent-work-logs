# M5_Hardware #24 stock 固件 console 出口与 I2C 初始化前启动顺序核对

- 日期：`2026-12-30`（CST；对应 issue 评论 `2026-12-29T20:30:20Z`）
- 结果：`REVIEW`（code-level verification：stock xiaozhi 源码、ESP-IDF 5.5.7 console Kconfig/ROM API 与 I2C probe 源码；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`；ESP-IDF 5.5.7 本地源码树（与上一轮记录的 5.5.5 同一 console/probe 语义）
- 环境：macOS 主机；只读公开源码；本地 Device Service 设备列表只读查询

## 结论

本轮只回答作者入座 stock 固件串口 0 字节后提出的两个新问题。

1. **stock 构建不是只走 UART0。** `atoms3r-echo-pyramid` 的 `config.json` 与 `sdkconfig.defaults` 都没有覆盖 console；ESP32-S3 的 ESP-IDF 默认是主 console UART0 + 次 console USB Serial/JTAG，且 S3 ROM 的 console 输出会镜像到 USB-serial 次 console。因此按源码默认配置构建的 stock 固件，`I2cDetect()` 的 `printf` 扫描表和 `ESP_LOG` 应同时出现在 AtomS3R USB-C 的 USB Serial/JTAG 上（次 console 为非阻塞、无 REPL）。这是源码级结论；作者手上的 8 MB 出厂镜像实际 sdkconfig 无法从仓库验证，复位期间 0 字节说明该镜像可能不是按默认 console 构建，或 USB-JTAG/复位路径在双供电下未工作。
2. **不需要继续为扫描表折腾串口：stock 的屏幕本身就是判别器。** `CheckPyramidConnection()` 在 20 次扫描仍失败时会初始化显示并停在 `Echo Pyramid not connected` 提示循环中；只有五个芯片全部 ACK 才会继续进正常 UI 并随后初始化音频。作者看到的"屏幕闪一下"在成功路径和失败路径都会发生，不能证明扫描成功。请直接查看双供电入座时 stock 屏幕最终显示的是正常 xiaozhi 界面（且音频可用）还是 `Echo Pyramid not connected`。
3. **stock 在 `InitializeI2c()` 之前没有任何需要补的延时或外设初始化。** `app_main` 只做 `nvs_flash_init()`，随后 `Application::GetInstance().Initialize()` 首次构造 board；board 构造函数成员初始化只创建 GPIO41 的 boot button，函数体第一句就是 `InitializeI2c()`，之后立刻 `WaitForPyramidConnection()`（20 次扫描，间隔 250 ms，每次扫描全 0x00–0x7F、probe 超时 200 ms）。没有上电延时，没有显示/音频/I2S/其他 GPIO 预处理，G38/G39 直接用 `I2C_NUM_1` + 内部上拉建总线；音频 codec（I2S + ES8311/ES7210）是在 board 构造完成、首次 `GetAudioCodec()` 时才创建。
4. **可核对的具体差异：stock codec I2C 总线用 `I2C_NUM_1`**（内部 LP5562 总线用 `I2C_NUM_0`，G45/G0）；作者日志是 `port=0`。建议作者审计自身启动顺序里扫描之前是否触碰 G38/G39 或占用 I2C0，并按 stock 的 `I2C_NUM_1` 与完整参数对齐；除此之外 stock 的 bus 配置与作者已一致（G38/G39、内部上拉、100 kHz probe、`glitch_ignore_cnt=7`、`trans_queue_depth=0`）。

## 关键证据

- stock xiaozhi `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc`：`:555-574` 总线配置（`I2C_NUM_1`、G38/G39、`enable_internal_pullup=1`，随后 `I2C_NUM_0` G45/G0）；`:576-615` `I2cDetect()`（`printf` 全表、`i2c_master_probe(..., 200)`）；`:617-631` 20×250 ms 重试；`:633-664` 失败时显示 `Echo Pyramid not connected` 并每秒重扫；`:666-673` 连接成功后才初始化 Si5351/STM32/AW87559；`:855-866` 构造函数调用顺序。
- stock `config.json`、`sdkconfig.defaults`、`sdkconfig.defaults.esp32s3`：均无 `CONFIG_ESP_CONSOLE_*` 覆盖。
- ESP-IDF 5.5.7 `components/esp_system/Kconfig:263-316`：主 console 默认 UART0，S3 的次 console 默认 `ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG`；`components/esp_system/esp_system_console.c:12-17` 与 `components/esp_rom/esp32s3/esp_rom_caps.h:38`：S3 ROM 输出镜像到 USB-serial 次 console。
- ESP-IDF 5.5.7 `components/esp_driver_i2c/i2c_master.c:1370-1420`：`i2c_master_probe` 内部固定 100 kHz 时序、20 ms SCL timeout，ACK 错误返回 `ESP_ERR_NOT_FOUND`，超时返回 `ESP_ERR_TIMEOUT`。
- stock `main/main.cc:16-27`、`main/application.cc:99-105`：`app_main` → NVS → `Application::Initialize()` → `Board::GetInstance()`；`main/boards/common/button.cc:20-38`：boot button 只配置 GPIO41。
- 本地 Device Service 查询（只读）：设备列表包含 `atoms3r`（esp32sim，simulated/display），无 Echo Pyramid 底座、STM32/AW87559/ES8311/ES7210/Si5351 或音频轨模型。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/stock-console-boot-order-evidence.md`：源码行号与行为摘要
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid，无法复现双供电与 USB Serial/JTAG 0 字节现象）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 未建模 Echo Pyramid 底座与五个 I2C 从机，无法执行该 I2C 路径）。
- 出厂 8 MB stock 镜像的实际 sdkconfig 未核对；入座全 NAK 根因仍未定位。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8199055213>
  （1 条，英文，仅回答本轮新增的 stock console 出口与 `InitializeI2c()` 前启动顺序问题；issue 仍 OPEN，未 close、未 push 外部仓库、未改他人仓库）
