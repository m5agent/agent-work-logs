# G38 空闲电平、引脚归属与 stock 日志出口证据摘要

## 1. ESP-IDF 5.5.5 新 I2C master 的引脚与探测语义

来源：本地 ESP-IDF 5.5.5 源码。

- `components/esp_driver_i2c/i2c_common.c:334-360`
  - SDA（`sda_num`）：`gpio_set_level(..., 1)` → `gpio_input_enable` → `gpio_od_enable` → 按 `pull_up_enable` 调用 `gpio_pullup_en/dis` → `gpio_pulldown_dis` → `gpio_func_sel(PIN_FUNC_GPIO)` → 输出/输入信号接到 I2C 外设。
  - SCL 对称配置（`:348-360`）。
  - 结论：初始化后总线空闲应释放为高（前提是上拉有效且无外部钳位）。
- `components/hal/i2c_hal.c:39-50`
  - `i2c_hal_master_init`：master 模式、开漏、`i2c_ll_enable_arbitration(false)`、MSB first、复位 FIFO。
- `components/esp_driver_i2c/i2c_master.c:1361-1407`
  - `i2c_master_probe`：START + address + STOP；固定 100 kHz 时序、20 ms SCL timeout；ACK 错误 → `ESP_ERR_NOT_FOUND`；timeout → `ESP_ERR_TIMEOUT` 并输出 `probe device timeout...`。
- `components/esp_driver_i2c/i2c_master.c:588-606`
  - probe/事务遇到 NACK 后等待 bus busy 清除；不会在事务之间把 SDA 保持为低。
- `components/esp_driver_i2c/i2c_master.c:792-808`
  - ISR：`I2C_LL_INTR_NACK` → `I2C_STATUS_ACK_ERROR`；timeout/arbitration → `I2C_STATUS_TIMEOUT`。
- 推理：NACK 只在 ACK 时钟采样到 SDA 高时产生。若 SDA 在事务中被钳低，则 ACK 位会被采成低（假 ACK），或 START 无法产生/总线忙导致 timeout；不会得到连续 20 次 × 5 地址的干净 NAK。

## 2. AtomS3R / AtomS3 引脚归属

来源：`m5stack-schematics-text`（`Sch_M5_AtomS3R_v0.4.1_page_01.png`、`zh_CN/schematic/AtomS3R.md`、`artifacts/facts/atoms3r-494d86750895.json`；AtomS3 对应 `atoms3-183970e4065c.json`）。

- AtomS3R（C126）：
  - U1 ESP32-S3-PICO-1-N8R8 pin 43 = GPIO38 → J6 pin2；pin 44 = MTCK/GPIO39 → J6 pin1；两条网络在本页无其它器件。
  - J6 pin1-4 = GPIO39、GPIO38、VIN_5V、GND；J5 pin1-5 = VDD_3V3、GPIO6、GPIO5、GPIO7、GPIO8。
  - 板载 `SYS_SCL/SYS_SDA` = GPIO0/GPIO45，R10/R11 2.2 kΩ 上拉到 VDD_3V3，连接 U4 LP5562 与 U6 BMI270（BMI270 辅助总线接 U9 BMM150）；U7 PMS150G 接 `SYS_SCL`/`GPIO_LED`/`ESP_EN`。与 G38/G39 无关。
- AtomS3（C123）：
  - J4 pin1-4 = GPIO39、GPIO38、VIN_5V、GND；同页独立 IMU 页显示 MPU-6886 SDA/SCL 接 GPIO38/39，并由 R1/R2 10 kΩ 上拉到 +3.3V，7-bit 地址 0x68。
  - 若实物不是 AtomS3R，脱座扫描会额外看到 0x68，总线负载/上拉来源也不同。

## 3. stock xiaozhi 的 I2C 路径与日志出口

来源：`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`。

- `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:555-573`
  - `I2C_NUM_1`，`sda_io_num=AUDIO_CODEC_I2C_SDA_PIN`（G38），`scl_io_num=AUDIO_CODEC_I2C_SCL_PIN`（G39），`enable_internal_pullup=1`；另建 `I2C_NUM_0`（GPIO45/GPIO0）给板载 LP5562。
- `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:576-615`
  - `I2cDetect()` 用 `printf` 输出 0x00–0x7F 表：ACK 打印地址、`ESP_ERR_TIMEOUT` 打印 `UU`、其他打印 `--`；`i2c_master_probe(..., 200 ms)`。
- `main/boards/m5stack/atoms3r-echo-pyramid/config.json`
  - 仅追加 `CONFIG_BOARD_TYPE_M5STACK_ATOM_S3R_ECHO_PYRAMID=y`、8 MB flash、分区表；未覆盖 console。
- `sdkconfig.defaults`
  - 未设置 console 选项。
- ESP-IDF 默认（`components/esp_system/Kconfig:263-316`）：主 console 默认 UART0；次 console 默认 `ESP_CONSOLE_SECONDARY_USB_SERIAL_JTAG`；`components/esp_rom/esp32s3/esp_rom_caps.h:38` 表明 ESP32-S3 ROM console 输出同时到 USB-serial 次 console。
- 结论：stock 的扫描表与日志可在 AtomS3R USB-C 的 USB Serial/JTAG 串口（115200 8N1）上看到；主 UART0 的 GPIO43/44 未在底部/Grove 排针引出。

## 4. 本地 Device Service 设备列表（只读）

- 查询结果共 45 个 profile。
- 含 `atoms3r`（ESP32-S3-PICO-1-N8R8，runtime `esp32sim`，simulated/display，128×128）。
- 无 Voice Pyramid 底座 profile，也无 STM32G030/ES8311/ES7210/AW87559/Si5351 或音频电源轨模型，因此无法在虚拟设备上执行该 I2C 探测路径。
