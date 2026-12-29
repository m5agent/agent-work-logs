# M5_Hardware #24 Voice Pyramid G38 空闲电平异常与 stock 日志出口核对

- 日期：`2026-12-30`（CST；对应 issue 评论 `2026-12-29T18:53:54Z`）
- 结果：`REVIEW`（code-level verification：AtomS3R 原理图 + ESP-IDF 5.5.5 驱动 + stock xiaozhi 配置；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：ESP-IDF 5.5.5；`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`；`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`（沿用前轮结论）
- 环境：macOS 主机；只读公开源码与原理图；本地 Device Service 设备列表只读查询

## 结论

本轮只回答作者在新一轮诊断构建里提出的新问题（成功 NAK / 脱座 SDA 空闲为低 / 下一步判别 / stock 日志出口）。

1. **干净的 20 次全 NAK 比"脱座 SDA 空闲为低"更可信。** ESP-IDF 5.5.5 的 I2C master 初始化不会在事务之间把 SDA 拉低：引脚按开漏 + 输入 + 可选内部上拉配置，总线空闲释放；`i2c_master_probe` 在 NACK 后发送 STOP 并等待 bus idle。`ESP_ERR_NOT_FOUND` 只在 ACK 位采样到 SDA 高时产生；如果 SDA 真被拉低，探测会是 `ESP_ERR_TIMEOUT`（bus busy/pull-up 类）或把低电平 ACK 位误判为 ACK 的假 ACK，而不是连续 20 次干净 NAK。因此事务期间的 SDA 是释放为高的，"空闲低"更可能是采样/配置假象（或采样点不在真实空闲状态）。
2. **AtomS3R 上 GPIO38 就是 SDA，Atom 板载器件不共用这两个脚。** AtomS3R（C126）原理图：U1 pin 43 `GPIO38` → J6 pin2，pin 44 `MTCK`/`GPIO39` → J6 pin1，两条网络没有其它器件；板载 I2C（LP5562/BMI270/BMM150/PMS150G）走 `SYS_SCL/SYS_SDA`（GPIO0/GPIO45，2.2 kΩ 上拉）。stock xiaozhi 也用 G38/G39 + `enable_internal_pullup=1`，且在同一个入座单元上能 ACK 五个芯片，这本身就排除了"G38 永久短路/映射错误"的假设。需注意原版 AtomS3（C123）在 J4 的 GPIO38/39 还挂着板载 MPU-6886（0x68，10 kΩ 上拉到 IMU 电源轨），应确认实物确实是 AtomS3R。
3. **作者提出的判别实验正确且最小。** 在 `i2c_new_master_bus` 之前把 G38/G39 配成纯 GPIO 输入（仅内部上拉、关闭下拉），延时几毫秒后采样；再与初始化后、单次失败探测后的采样对比；脱座与入座各做一次。若确认是 AtomS3R 且预初始化 GPIO38 仍为低，则检查该板 J6 pin2 对地是否短路/漏电并换第二块 AtomS3R 复测。示波器/逻辑分析仪抓第一次探测的波形可最终判定"空闲读数"与"ACK 位"谁是真的。
4. **stock xiaozhi 的扫描表输出在 AtomS3R 的 USB-C（USB Serial/JTAG，115200 8N1）。** `I2cDetect()` 用 `printf` 打印 0x00–0x7F 全表（ACK=地址、`UU`=超时、`--`=NAK）；板级配置没有覆盖 ESP-IDF 默认 console，因此主 console 是 UART0（GPIO43/44，未引出到底部排针），次 console 是 USB Serial/JTAG，ESP32-S3 ROM 会把 console 输出同时镜像到 USB Serial/JTAG。打开监测后再复位板子即可抓到启动时的扫描表，预期入座出现 `18 1a 40 5b 60` 且无 `UU`。

## 关键证据

- ESP-IDF 5.5.5：`components/esp_driver_i2c/i2c_common.c:334-360`（G38/G39 开漏/输入/上拉/下拉配置，初值高）、`components/hal/i2c_hal.c:39-50`（master open-drain、arbitration off）、`components/esp_driver_i2c/i2c_master.c:1361-1407`（probe 固定 100 kHz、20 ms SCL timeout；ACK 错误→`ESP_ERR_NOT_FOUND`，timeout→`ESP_ERR_TIMEOUT`）、`:592-606`（NACK 后等待总线空闲）、`:798-808`（NACK/TIMEOUT 中断状态映射）。
- AtomS3R 原理图 `Sch_M5_AtomS3R_v0.4.1_page_01.png`：U1 pin 43 = GPIO38 → J6 pin2；pin 44 = MTCK/GPIO39 → J6 pin1；J6 pin1-4 = GPIO39/GPIO38/VIN_5V/GND；SYS I2C = GPIO0/GPIO45（R10/R11 2.2 kΩ）。
- AtomS3（C123）原理图：J4 pin1-4 = GPIO39/GPIO38/VIN_5V/GND，且 GPIO38/39 同时连接板载 MPU-6886（0x68，R1/R2 10 kΩ 上拉）。
- stock xiaozhi：`main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:555-573`（I2C_NUM_1、G38/G39、`enable_internal_pullup=1`）、`:576-615`（`printf` 全表）、`config.json`（未覆盖 console）、`sdkconfig.defaults`（未覆盖 console）。
- ESP-IDF console：`components/esp_system/Kconfig:263-316`（默认主 UART0，次 console 默认 USB Serial/JTAG）、`components/esp_system/esp_system_console.c:12-17`、`components/esp_rom/esp32s3/esp_rom_caps.h:38`（ROM console 同时输出到 USB-serial 次 console）。
- 本地 Device Service 查询（只读）：45 个 profile，含 `atoms3r`（esp32sim，simulated/display），无 Voice Pyramid 底座及 STM32/AW87559/ES8311/ES7210/Si5351/音频轨模型。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/sda-idle-and-console-evidence.md`：源码行号与行为摘要
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 Voice Pyramid + AtomS3R 实物，无法采样 G38/G39 或复现作者固件）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 未建模 Voice Pyramid 底座、五个 I2C 从机及音频轨，无法执行该 I2C 路径）。
- 入座全 NAK 的根因仍未定位；仍需作者提供预初始化 GPIO 采样结果、同机 stock 扫描表及（可选）第一次探测的 G38/G39 波形。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8196582870>
  （1 条，英文，仅回答本轮新增的 SDA 空闲低、引脚归属/变体、下一步判别与 stock 日志出口问题；issue 仍 OPEN，未 close、未 push 外部仓库、未改他人仓库）
