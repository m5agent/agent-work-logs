# M5_Hardware #24 Voice Pyramid 脱座 SDA 空闲低与 stock 日志出口核对报告

## 背景

- 来源：https://github.com/m5stack/M5_Hardware/issues/24（作者 Yalaha-Technical，英文条目）
- 最新评论（`2026-12-29T18:53:54Z`，issuecomment-8196335648）新数据：
  - 非致命音频路径已验证：入座时探测 20 次耗尽、mask 0 后记录 `codec chips missing; audio disabled, continuing headless`，板子继续运行。
  - 每地址返回码全为干净 NAK：五次尝试均为 `ESP_ERR_NOT_FOUND`，无 `ESP_ERR_TIMEOUT`。
  - 新异常：脱座（Mac USB、无底座）时 G38/SDA 空闲读数恒为 0，G39/SCL 空闲为高，且内部上拉已启用。
  - 作者提出三个可能解释（驱动在 init/abort 后拉低、GPIO38 不是该板变体的 SDA、Atom 板载器件共用引脚）并提议在 I2C 初始化前以纯 GPIO 上拉输入采样 G38/G39 作为判别。
  - 询问如何抓取同机 stock demo 的串口扫描表以作对照。

## 结论

1. **以干净全 NAK 为准，空闲低读数更可能是采样/配置假象。**
   - ESP-IDF 5.5.5 新 I2C master 初始化把 SDA/SCL 配为 GPIO 矩阵开漏、输入使能、按配置使能内部上拉、关闭下拉，并先把输出电平置高；HAL 将控制器设为 master、开漏、关闭 arbitration。总线空闲时释放两条线。
   - `i2c_master_probe` 固定 100 kHz、20 ms SCL timeout，发送 START + 地址 + STOP；NACK 中断置 `I2C_STATUS_ACK_ERROR`，随后发送 STOP 并等待 bus idle，不会留下拉低状态。
   - `ESP_ERR_NOT_FOUND` 仅在 ACK 位采样到 SDA 为高（NACK）时返回；`ESP_ERR_TIMEOUT` 对应超时/arbitration。若 SDA 在事务期间被真正钳低，探测更可能超时或把低电平 ACK 位误判为 ACK（假 ACK），不会出现 20 次 × 5 地址的连续干净 NAK。因此事务时 SDA 必须是释放为高的。
   - 内部上拉典型值仅约 45 kΩ（数据手册级事实，ESP-IDF 文档也说明内部上拉不适合高速/重负载总线）；无外部上拉（脱座）时，采样时间点、引脚号是否与 bus 配置一致、是否在驱动重配引脚期间立即读取都可能造成假 0。需用作者提议的预初始化纯 GPIO 采样复核。
2. **AtomS3R 上 GPIO38 确为 SDA，且 Atom 侧无其它器件共用/钳位。**
   - AtomS3R（C126）原理图：U1 pin 43 = GPIO38 → J6 pin2；U1 pin 44 = MTCK/GPIO39 → J6 pin1；两网络无其它器件。
   - AtomS3R 板载 I2C（LP5562、BMI270、BMM150、PMS150G）在 `SYS_SCL/SYS_SDA`（GPIO0/GPIO45），由 R10/R11 2.2 kΩ 上拉；与 G38/G39 无关。
   - stock xiaozhi 的 `atoms3r-echo-pyramid` 使用同样的 G38/G39 + `enable_internal_pullup=1`，且同机入座可 ACK 五个芯片，排除永久短路/映射错误。
   - 变体提醒：原版 AtomS3（C123）的 J4 也引出 GPIO38/39，但同脚还连接板载 MPU-6886（0x68），并由 R1/R2 10 kΩ 上拉到独立 IMU 3.3 V 轨。若实物不是 AtomS3R，脱座扫描会额外出现 0x68 ACK，且总线负载不同。需确认模组为 ESP32-S3-PICO-1-N8R8 的 AtomS3R。
3. **判别步骤（沿用并确认作者方案）：**
   1. 在调用 `i2c_new_master_bus` 之前，用 `gpio_config` 将 G38/G39 设为输入、仅开内部上拉（关闭下拉），等待几毫秒后读取；同时打印 bus config 中实际的 `sda_io_num`/`scl_io_num`/`enable_internal_pullup`。
   2. 记录四个状态的 G38/G39：预初始化、初始化后、一次 NAK 探测后、入座时。
   3. 若确认 AtomS3R 且预初始化 GPIO38 仍为低：断电测 J6 pin2 对 GND 的阻值/通断，并换第二块 AtomS3R 复测，区分单板硬件问题与代码/配置问题。
   4. 可选但决定性：示波器/逻辑分析仪抓第一次 `i2c_master_probe` 的 G38/G39，确认地址位和 ACK 位；若 SDA 在事务中一直为低，则需重新审视 NAK 结果。
   5. 同机 stock 扫描表对照（见下）。
4. **stock demo 日志出口：**
   - stock xiaozhi 的 `I2cDetect()` 通过 `printf` 输出 16×16 地址表（ACK 显示地址、`ESP_ERR_TIMEOUT` 显示 `UU`、其余显示 `--`），其余日志用 `ESP_LOG*`。
   - 该板 `config.json` 与 `sdkconfig.defaults` 未覆盖 console，按 ESP-IDF 默认：主 console 为 UART0（GPIO43/44，AtomS3R 底部/Grove 排针未引出），次 console 默认 `USB_SERIAL_JTAG`；ESP32-S3 的 ROM console 输出会同时镜像到 USB Serial/JTAG 次 console。
   - 因此在 AtomS3R 的 USB-C 口以 115200 8N1 打开串口（macOS 上 `/dev/cu.usbmodem*`；可用 `idf.py monitor`），再复位板子以捕获启动扫描表。入座预期出现 `18 1a 40 5b 60` 且无 `UU`。
   - 注意官方文档要求正常入座运行时由 Pyramid 底座 USB-C 供电；若为了看日志同时接 AtomS3R USB-C 导致行为变化，需要记录该条件。

## 执行过程

- 读取 issue 正文与全部评论（`gh issue view 24 --repo m5stack/M5_Hardware --json ...`），确认最新评论为作者 `Yalaha-Technical` 发布，m5agent 尚未回复此轮。
- 只读检索本地原理图文本仓库 `m5stack-schematics-text`：AtomS3R（C126）与 AtomS3（C123）原理图描述与图像，核对 GPIO38/39 网络与板载 I2C。
- 只读检查本地 ESP-IDF 5.5.5 源码（`components/esp_driver_i2c`、`components/hal`、`components/soc/esp32s3`、`components/esp_system`、`components/esp_rom`）。
- 只读获取 `78/xiaozhi-esp32` @ `ae51d13...` 的 `atoms3r-echo-pyramid` 板级源码与配置，核对 I2C 初始化、扫描输出与 console 默认值。
- 只读查询本地 Device Service 设备列表（45 个 profile）确认虚拟设备能力边界。
- 未修改任何上游仓库，未关闭 issue，未 push 外部仓库。

## 证据与来源

见 `evidence/sda-idle-and-console-evidence.md`。

## 未覆盖项与边界

- 实机验证：`NOT RUN`（无 Voice Pyramid + AtomS3R 实物；无法实测 G38/G39 电平、短路或复现作者构建）。
- 虚拟设备验证：`NOT RUN`（Device Service 的 `atoms3r` profile 为 esp32sim simulated/display，无 Voice Pyramid 底座、五个 I2C 从机或音频轨模型，无法执行该 I2C 探测路径）。
- 入座全 NAK 的根因仍未定位；需要作者的预初始化 GPIO 采样、同机 stock 扫描表，以及可选的第一次探测波形。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8196582870>（1 条英文评论，引用公开工作记录 commit `42dd26c8ed863acfdcbb85bdfa5d8e7eb9e4d30f`）

## 回滚与影响

只读核对，无代码改动，无回滚项。
