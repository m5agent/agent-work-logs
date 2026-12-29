# STM32 总线钳位与 stock 探测日志证据摘要

## 1. STM32 启动与 I2C 引脚行为

来源：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`

- `code/Echo_Pyramid_APP/Core/Src/main.c:384-408`
  - 启动顺序：`HAL_Init()` → `SystemClock_Config()` → `MX_GPIO_Init()` → `MX_DMA_Init()` → `MX_I2C2_Init()` → `MX_IWDG_Init()` → `MX_TIM3_Init()` → `MX_TIM17_Init()` → `MX_ADC1_Init()` → `rgb_init()` → `user_i2c_init()` → `i2c2_it_enable()`。
  - `MX_I2C2_Init()` 之前没有任何对 PA11/PA12 的配置或驱动，GPIO 保持 STM32 复位态（高阻）。
- `code/Echo_Pyramid_APP/Core/Src/i2c.c:38-57`
  - 首次配置 PA11（I2C2_SCL）与 PA12（I2C2_SDA）：`LL_GPIO_MODE_ALTERNATE`、`LL_GPIO_OUTPUT_OPENDRAIN`、`LL_GPIO_PULL_UP`、`LL_GPIO_AF_6`。
  - `:72-84`：从机地址 `OwnAddress1 = 0x1A << 1`，`LL_I2C_EnableClockStretching(I2C2)`。
- `code/Echo_Pyramid_APP/Core/Src/i2c_ex.c:85-125`
  - 中断超时分支（`:88-97`）仅 `LL_I2C_DeInit`/`LL_I2C_Disable` 后 `user_i2c_init()` + `i2c2_it_enable()`，没有 GPIO 总线恢复或强制拉低。
  - 从机仅在 `LL_I2C_IsActiveFlag_ADDR(I2C2)` 地址匹配并处理读写时动作（`:99-125`）。
- `code/Echo_Pyramid_APP/Core/Src/main.c:487-500`
  - 时钟源选择 `HSI` + `PLL`，未启用外部 HSE 晶振，启动窗口为毫秒级。
- 整库检索 PA11/PA12、STM_SCL/STM_SDA：除 `i2c.c` 外没有其他应用/IAP 代码配置或驱动这两个引脚。
- 结论：STM32 固件没有在自身启动或复位期间把 SDA/SCL 驱动为低的路径；被按在复位中时引脚为高阻。

## 2. Stock xiaozhi 的探测与失败日志

来源：`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`

- `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:29-33`
  - 地址：Si5351 `0x60`、STM32 `0x1A`、AW87559 `0x5B`；重试 20 次、间隔 250 ms。
- `:555-573`
  - I2C_NUM_1，SDA/SCL 为 G38/G39，`.enable_internal_pullup = 1`。
- `:576-615`
  - `I2cDetect()` 扫描 `0x00–0x7F`，逐地址 `i2c_master_probe(i2c_bus_, address, pdMS_TO_TICKS(200))`。
  - `printf` 打印 16×16 表：ACK 打印地址；`ESP_ERR_TIMEOUT` 打印 `UU`；其他错误打印 `--`。
  - 仅当 ES8311、ES7210、Si5351、STM32、AW87559 全部 ACK 时 `is_pyramid_connected_ = true`。
- `:617-631`
  - `WaitForPyramidConnection()`：20 次循环，每次先 `I2cDetect()`；失败时 `ESP_LOGW(TAG, "Echo Pyramid not ready, retrying (%d/%d)", ...)`。
- `:633-664`
  - `CheckPyramidConnection()`：若未连接，初始化 LP5562、SPI、LCD、按键与背光，显示 `Echo Pyramid\nnot connected` 与错误/警告状态；随后 `while (1)` 每秒 `ESP_LOGE(TAG, "Echo Pyramid is disconnected")` 并重扫；连续两次成功才重启。
- `:666-674`
  - `InitializePyramidDevices()` 在连接成功后才会初始化 Si5351/STM32/彩灯/AW87559。
- `:855-865`
  - 构造函数顺序：`InitializeI2c()` → `WaitForPyramidConnection()` → `CheckPyramidConnection()` → `InitializePyramidDevices()` → …。
- 结论：stock demo 会检查并记录失败探测；全 NAK 时会显示错误页并持续报错，不会静默继续初始化音频。

## 3. ESP-IDF 探测返回码与 reset reason

来源：ESP-IDF 5.5.5 本地源码

- `components/esp_driver_i2c/i2c_master.c:1387-1408`
  - `i2c_master_probe` 内部固定 100 kHz 时序、20 ms SCL timeout。
  - `I2C_STATUS_ACK_ERROR` → `ESP_ERR_NOT_FOUND`；`I2C_STATUS_TIMEOUT` → `ESP_ERR_TIMEOUT` 并记录 `probe device timeout...`。
- `components/esp_system/include/esp_system.h:24-40`
  - 枚举顺序：`ESP_RST_UNKNOWN=0`、`ESP_RST_POWERON=1`、`ESP_RST_EXT=2`、`ESP_RST_SW=3`、`ESP_RST_PANIC=4`、`ESP_RST_INT_WDT=5`、`ESP_RST_TASK_WDT=6`、`ESP_RST_WDT=7`、`ESP_RST_DEEPSLEEP=8`、`ESP_RST_BROWNOUT=9`、`ESP_RST_SDIO=10`、`ESP_RST_USB=11`。

## 4. 本地 Device Service 设备列表（只读查询）

- 查询结果共 45 个 profile。
- 含 `atoms3r`（ESP32-S3-PICO-1-N8R8，runtime `esp32sim`，`simulated` display，128×128，驱动 ST7735/GC9107）。
- 无 Voice Pyramid 底座 profile，也无 STM32G030/ES8311/ES7210/AW87559/Si5351 或音频电源轨模型，因此无法在虚拟设备执行该底座 I2C 路径。
