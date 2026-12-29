# Stock xiaozhi console 与启动顺序证据摘要

固定版本：`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`；ESP-IDF 5.5.7（本地只读源码树）。

## 1. console 配置

- `main/boards/m5stack/atoms3r-echo-pyramid/config.json`:
  - `sdkconfig_append` 仅包含 `CONFIG_BOARD_TYPE_M5STACK_ATOM_S3R_ECHO_PYRAMID=y`、`CONFIG_ESPTOOLPY_FLASHSIZE_8MB=y`、`CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions/v2/8m.csv"`。
- `sdkconfig.defaults` / `sdkconfig.defaults.esp32s3`:
  - 无 `CONFIG_ESP_CONSOLE_*` 条目。
  - `sdkconfig.defaults:6` 有 `CONFIG_BOOTLOADER_LOG_LEVEL_NONE=y`。
- `components/esp_system/Kconfig:263-316`（IDF 5.5.7）:
  - `choice ESP_CONSOLE_UART` default `ESP_CONSOLE_UART_DEFAULT`（UART0）。
  - `choice ESP_CONSOLE_SECONDARY` default `ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG`（依赖 `SOC_USB_SERIAL_JTAG_SUPPORTED`）。
- `components/esp_rom/esp32s3/esp_rom_caps.h:38`:
  - `#define ESP_ROM_CONSOLE_OUTPUT_SECONDARY (1)`，ROM console 输出函数同时输出到 USB-serial 次 console。
- `components/esp_system/esp_system_console.c:12-17`:
  - `esp_rom_output_tx_one_char(c)` 后仅在 `CONFIG_ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG && !ESP_ROM_CONSOLE_OUTPUT_SECONDARY` 时补调 `esp_rom_usb_serial_putc(c)`。

## 2. 屏幕失败提示与扫描逻辑

`main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc`：

- `:576-615` `I2cDetect()`：`printf` 表头与 0x00–0x7F 逐地址 `i2c_master_probe(i2c_bus_, address, pdMS_TO_TICKS(200))`；ACK 打印地址，`ESP_ERR_TIMEOUT` 打印 `UU`，其它打印 `--`；五个地址全部命中才置 `is_pyramid_connected_ = true`。
- `:617-631` `WaitForPyramidConnection()`：最多 `PYRAMID_POWER_ON_RETRY_COUNT`=20 次，失败 `vTaskDelay(250 ms)`。
- `:633-664` `CheckPyramidConnection()`：未连接时 `InitializeLp5562()`、`InitializeSpi()`、`InitializeLcdDisplay(DetectLcdPanel())`、`InitializeButtons()`，`display_->SetStatus(ERROR)`、`display_->SetEmotion("warning")`、`display_->SetChatMessage("system", "Echo Pyramid\nnot connected")`，随后每秒重扫；重连确认后 `esp_restart()`。
- `:666-673` `InitializePyramidDevices()`：仅在连接成功后初始化 Si5351、STM32 控制、AW87559。

## 3. 启动顺序

- `main/main.cc:16-27`: `nvs_flash_init()` → `Application::GetInstance().Initialize()`。
- `main/application.cc:99-113`: `Board::GetInstance()` 首次构造 board；随后 `GetDisplay()`、`GetAudioCodec()`（构造 `PyramidAudioCodec`，I2S + ES8311/ES7210）。
- `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:855-866`:

```
AtomS3rEchoPyramidBoard() : boot_button_(BOOT_BUTTON_GPIO) {
    InitializeI2c();
    WaitForPyramidConnection();
    CheckPyramidConnection();
    InitializePyramidDevices();
    InitializeLp5562();
    InitializeSpi();
    InitializeLcdDisplay(DetectLcdPanel());
    InitializeButtons();
    GetBacklight()->RestoreBrightness();
}
```

- `main/boards/common/button.cc:20-38`: `Button(gpio_num)` 仅调用 `iot_button_new_gpio_device`，配置 GPIO41。

## 4. bus 配置与 probe

- `atoms3r_echo_pyramid.cc:555-574`:

```
.i2c_port = I2C_NUM_1,
.sda_io_num = AUDIO_CODEC_I2C_SDA_PIN,   // GPIO38 (config.h)
.scl_io_num = AUDIO_CODEC_I2C_SCL_PIN,   // GPIO39 (config.h)
.clk_source = I2C_CLK_SRC_DEFAULT,
.glitch_ignore_cnt = 7,
.intr_priority = 0,
.trans_queue_depth = 0,
.flags = { .enable_internal_pullup = 1 },
```

随后建立 `I2C_NUM_0`、SDA=GPIO45、SCL=GPIO0 的内部总线。

- `main/boards/m5stack/atoms3r-echo-pyramid/config.h` 其余引脚：I2S WS=8/BCLK=6/DIN=5/DOUT=7；LCD CS=14/DC=42/RST=48/MOSI=21/SCLK=15；BOOT=41；无 G38/G39 冲突外设。
- `components/esp_driver_i2c/i2c_master.c:1370-1420`（IDF 5.5.7）: `i2c_master_probe` 固定 `i2c_hal_set_bus_timing(hal, 100000, ...)` 与 20 ms SCL timeout；`I2C_STATUS_ACK_ERROR` → `ESP_ERR_NOT_FOUND`，`I2C_STATUS_TIMEOUT` → `ESP_ERR_TIMEOUT`。

## 5. 本地 Device Service 只读查询

- `GET http://127.0.0.1:8787/api/v1/devices`：45 个设备 profile；与 Atom 相关含 `atoms3r`（C126，esp32sim，simulated/display）、`atoms3`、`atoms3-lite` 等；无 Voice Pyramid / Echo Pyramid 底座或 STM32/AW87559/ES8311/ES7210/Si5351 模型。
