# M5_Hardware #24 stock 固件 console 出口与 I2C 初始化前启动顺序核对

## 背景

上一轮已确认脱座 SDA 空闲低是弱内部上拉采样过早的假象，作者接着在同一入座单元上烧录出厂 stock 镜像采集 `I2cDetect()` 扫描表：屏幕闪动、stock 在启动，但 Atom USB-C 的 USB Serial/JTAG 在多次 RTS-only EN 复位与 30 s 监听下返回 0 字节。作者提出两个新问题：

1. stock 构建是否根本不向 USB Serial/JTAG 镜像 console，只走 UART0（GPIO43/44）？若是则跳过 stock 扫描表实验。
2. 若 stock 在入座时正常启动而作者构建全 NAK，stock 的 `InitializeI2c()` 之前是否有遗漏的延时或外设初始化？作者给出的 stock bus 配置与其自身日志已一致。

## 核对结果

### 1. stock 的 console 配置

- `main/boards/m5stack/atoms3r-echo-pyramid/config.json` 的 `sdkconfig_append` 仅设置 board 类型、8 MB flash 与 8m 分区表，不含 `CONFIG_ESP_CONSOLE_*`。
- `sdkconfig.defaults` 与 `sdkconfig.defaults.esp32s3` 也不含 console 覆盖；仅 `CONFIG_BOOTLOADER_LOG_LEVEL_NONE=y`（这会影响 bootloader 日志，不影响 app console）。
- ESP-IDF 5.5.7 `components/esp_system/Kconfig:263-316`：`ESP_CONSOLE_UART` 默认 `ESP_CONSOLE_UART_DEFAULT`（UART0）；在支持 USB Serial/JTAG 的芯片（含 ESP32-S3）上，`ESP_CONSOLE_SECONDARY` 默认为 `ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG`。
- `components/esp_rom/esp32s3/esp_rom_caps.h:38`：`ESP_ROM_CONSOLE_OUTPUT_SECONDARY (1)`，S3 ROM output 函数本身就把 console 输出镜像到 USB-serial 次 console；因此 `esp_system_console.c` 中 `#if CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG && !ESP_ROM_CONSOLE_OUTPUT_SECONDARY` 分支在 S3 不额外调用，ROM 已负责镜像。
- 结论：按仓库默认 sdkconfig 构建的 stock 固件会把 `I2cDetect()` 的 `printf` 表和 `ESP_LOG` 输出到 USB Serial/JTAG（次 console 非阻塞、无 REPL）。作者手上的 8 MB 出厂镜像实际 sdkconfig 无法从源码仓库核对；复位期间 0 字节可能来自该镜像关闭了次 console/只留 UART0，或双供电下 USB-JTAG 数据/复位路径未工作。
- 更重要的是：不需要该扫描表即可完成判别。`CheckPyramidConnection()`（`atoms3r_echo_pyramid.cc:633-664`）在扫描失败时初始化显示、显示 `Echo Pyramid / not connected` 并进入无限重扫循环；成功时才继续 `InitializePyramidDevices()`（`:666-673`）。屏幕闪动在两条路径都会出现（显示都在失败路径里初始化），不能单独证明扫描成功。查看屏幕最终内容即可：正常 xiaozhi UI/可用音频 = stock 五芯片全部 ACK；`Echo Pyramid not connected` = stock 在同样双供电条件下也全 NAK。

### 2. stock 启动顺序与 bus 配置差异

启动链路：

1. `main/main.cc:16-27`：`app_main` → `nvs_flash_init()` → `Application::GetInstance().Initialize()`。
2. `main/application.cc:99-105`：`Application::Initialize()` 第一行 `Board::GetInstance()`，首次构造 `AtomS3rEchoPyramidBoard`，然后才 `GetDisplay()` 等。
3. `atoms3r_echo_pyramid.cc:855-866` 构造函数：
   - 成员初始化列表创建 `boot_button_(BOOT_BUTTON_GPIO)`，`Button` 构造仅通过 `iot_button_new_gpio_device` 配置 GPIO41（`main/boards/common/button.cc:20-38`）。
   - 函数体顺序：`InitializeI2c()` → `WaitForPyramidConnection()` → `CheckPyramidConnection()` → `InitializePyramidDevices()` → `InitializeLp5562()` → `InitializeSpi()` → `InitializeLcdDisplay(DetectLcdPanel())` → `InitializeButtons()` → `GetBacklight()->RestoreBrightness()`。
4. 音频 codec（`PyramidAudioCodec`：I2S 通道 + ES8311/ES7210）只在 board 构造结束、`Application::Initialize()` 里首次 `GetAudioCodec()` 时创建（`application.cc:110` 附近），晚于所有 I2C 扫描。

因此 `InitializeI2c()` 之前没有任何上电延时、外设初始化或 GPIO38/39 复用操作；stock 在 `i2c_new_master_bus` 之后立即开始第一轮扫描，没有 wait-for-power-settle 步骤可以抄。

bus 配置（`:555-574`）：

- codec/dock bus：`I2C_NUM_1`，SDA=GPIO38，SCL=GPIO39，`clk_source=I2C_CLK_SRC_DEFAULT`，`glitch_ignore_cnt=7`，`intr_priority=0`，`trans_queue_depth=0`，`enable_internal_pullup=1`。
- 内部 bus：`I2C_NUM_0`，SDA=GPIO45，SCL=GPIO0，同样配置。
- 扫描（`:576-615`）：对 0x00–0x7F 全部地址逐一 `i2c_master_probe(i2c_bus_, address, pdMS_TO_TICKS(200))`；IDF 5.5.7 `i2c_master_probe` 内部固定 100 kHz、20 ms SCL timeout（`i2c_master.c:1370-1420`）。
- 重试（`:617-631`）：最多 20 轮，每轮全表扫描，失败后 `vTaskDelay(250 ms)`。

与作者已记录日志的差异：stock codec bus 使用 `I2C_NUM_1`，作者日志为 `port=0`。在 ESP32-S3 上 GPIO matrix 允许任意外设实例路由到任意引脚，端口号本身不应改变物理波形；但若作者构建在扫描前已用 I2C0 做了别的总线/外设初始化，就可能形成冲突或遗留状态。建议核对扫描前是否有任何 G38/G39 或 I2C0 操作、是否完整匹配上述 bus 参数，并注意 stock 只在全表扫描中探测 128 个地址。

## 证据等级与限制

- 证据等级：`code-level verification`。
- 实机验证：`NOT RUN`（无 AtomS3R + Voice Pyramid 实物）。
- 虚拟设备验证：`NOT RUN`：本地 Device Service 设备列表含 `atoms3r`（esp32sim simulated/display）等 45 个 profile，但没有 Echo Pyramid 底座、STM32/AW87559/ES8311/ES7210/Si5351 或音频轨模型，无法在该环境执行 dock I2C 路径。
- 出厂 8 MB stock 镜像的实际 sdkconfig 未能核对；入座全 NAK 的根因仍未定位。

## 评审边界

只读处理：未修改他人仓库、未 push 上游、未关闭 issue；仅在本工作记录仓库归档并发布一条英文评论。
