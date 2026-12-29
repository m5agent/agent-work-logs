# 共享通路、电源轨与测量点证据摘录

固定版本：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；stock `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`；ESP-IDF 5.5.5；Voice Pyramid 原理图（2025-07-28）。

## 1. 供电树与 I2C 归属（原理图第 1–2 页）

- `USB_IN -> U6 AW32901FCR -> USB_5V`；U6 `nEN` 经 `R21 0R` 接地、`OVLO` 接地，5 V 输入即输出，不受 STM32 门控。
- `USB_5V -> L2 100R@100MHz -> U9 TPS7A2033PDBVR -> AUDIO_VDD`；U9 `EN` 与 `IN` 直接相连。
- 从设备供电域：
  - ES8311（`0x18`，CE 接 GND）与 ES7210（`0x40`，AD0/AD1 接 GND）：`AUDIO_VDD`。
  - AW87559（`0x5B`）：`USB_5V`；`RSTN` 由 `SPK_RST` 控制并另经 R5 上拉到 `SYS_3V3`。
  - Si5351（`0x60`）：`SYS_3V3`。
  - STM32G030F6P6（`0x1A`）：`SYS_3V3`；`PA11/PA12` 为 I2C2 SCL/SDA。
- I2C 上拉：R22（SCL）/R23（SDA）4.7 kΩ 到 `MAIN_3V3`（AtomS3R 3V3 经 J5 提供；J5 pin 3 为 `SYS_3V3`）。
- 连接器：`J5` 12-pin 板对板（3.3 V/5 V、I2C、I2S、GND）；`J3 ISP` 5-pin：pin1 `SYS_3V3`、pin2 `SWCLK`、pin3 `SWDIO`、pin4 `RST`、pin5 `GND`。
- STM32 `NRST`：R17 2 kΩ + C55 4.7 µF，到 0.7·VDD 约 16 ms。

## 2. 总线行为与探测语义

- STM32 固件（`Core/Src/i2c.c:28-88`、`Core/Src/main.c:384-408,448-466`）：PA11/PA12 复位为高阻，`MX_I2C2_Init()` 才配置 AF6 开漏与内部上拉；仅传输期间驱动；I2C 超时分支只重初始化 I2C2；HSI+PLL 无外部晶振，启动窗口为毫秒级。
- STM32 失败时不会钳低总线；若总线被钳低，ESP-IDF 探测会返回 `ESP_ERR_TIMEOUT`（stock `I2cDetect` 打印 `UU`），若 ACK 位采到高则返回 `ESP_ERR_NOT_FOUND`（`--`）。
- `i2c_master_probe`（`i2c_master.c:1361-1408`）固定 100 kHz、20 ms SCL 超时；`I2C_STATUS_ACK_ERROR` → `ESP_ERR_NOT_FOUND`；`I2C_STATUS_TIMEOUT` → `ESP_ERR_TIMEOUT`。
- ESP32-S3 GPIO 内部上拉典型约 45 kΩ，因此脱座（无底座 R22/R23）时 SDA/SCL 空闲读数也可为高。
- stock xiaozhi（`atoms3r_echo_pyramid.cc:555-674,855-866`）：`InitializeI2c()` 后立即扫描 0x00–0x7F，重试 20×250 ms；失败走 `CheckPyramidConnection()` 显示 warning + "Echo Pyramid not connected" 并每秒重扫；五个地址全 ACK 才继续初始化。

## 3. 预期电压与测量点

| 网络 | 测点 | 预期 |
| --- | --- | --- |
| `SYS_3V3` / `MAIN_3V3` | J5 pin 3、STM32 VDD、Si5351 VDD、R22/R23 上端、J3 pin 1 | 3.3 V ±5% |
| `USB_5V` | U6 OUT / L2 输入、AW87559 VDD、U9 IN 侧 | 约 5 V（4.75–5.25 V） |
| `AUDIO_VDD` | U9 OUT、ES8311/ES7210 VDD | 3.3 V ±5% |
| STM32 `NRST` | J3 pin 4 / C55 | 上电后约 3.3 V |
| SDA/SCL 对 `MAIN_3V3`（断电） | 底座 R22/R23 | 约 4.7 kΩ |
| J5 两侧对应脚（断电） | SDA/SCL/GND/3V3 | 几 Ω（连通） |

## 4. 本地 Device Service 只读查询

- 本机 Device Service `/api/v1/devices` 只读查询（2026-12-30）：45 个 profile，含 `atoms3r`（esp32sim，simulated/display）；无 Voice Pyramid / Echo Pyramid 底座 profile，也无 STM32G030、ES8311、ES7210、AW87559、Si5351 或电源轨模型，因此该路径无法虚拟验证。
