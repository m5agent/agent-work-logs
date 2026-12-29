# M5_Hardware #24 Voice Pyramid STM32 总线钳位与 stock 探测日志核对

- 日期：`2026-12-30`（CST；对应 issue 评论 `2026-12-29T17:19:51Z`）
- 结果：`REVIEW`（code-level verification：STM32 固件 + stock xiaozhi 驱动 + ESP-IDF 探测语义；实机与虚拟设备 NOT RUN）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5_Hardware/issues/24
- 源码版本：`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`；`78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`；ESP-IDF 5.5.5
- 环境：macOS 主机；只读公开源码；本地 Device Service 设备列表只读查询

## 结论

本次只回答作者新增的两个问题：

1. **STM32 不会在自身启动期间把 SDA/SCL 驱动为低。** PA11/PA12 在 `MX_I2C2_Init()` 之前保持复位态高阻，之后才配置为 AF6 开漏与内部上拉；应用固件没有在 I2C 事务之外拉低总线或做 GPIO 总线恢复；即使 STM32 被按在复位中，引脚仍是高阻而不是低电平。它使用 HSI+PLL、无外部晶振，启动窗口是毫秒级；从机只能在被寻址到 `0x1A` 后拉伸 SCL，不能钳死整条共享总线。5 秒重试窗口不可能被 STM32 启动窗口挡住。
2. **stock xiaozhi 确实检查并记录探测失败。** 它先扫描 `0x00–0x7F` 并用 `printf` 打印整张地址表（`xx`=ACK、`UU`=timeout、`--`=NAK），只有五个地址全部 ACK 才算连接；`WaitForPyramidConnection()` 重试 20×250 ms，每次失败记录 `ESP_LOGW`；20 次仍失败则由 `CheckPyramidConnection()` 初始化屏幕、显示 “Echo Pyramid not connected”、每秒 `ESP_LOGE` 并持续重扫，直到重连后重启。它不会静默跳过失败探测，也不会在 mask 0 时继续初始化 Si5351/音频。

补充：作者报告的 `reset reason 11` 是 `ESP_RST_USB`，只描述那次 USB 启动，不能说明入座启动如何结束；另外其脱座日志仍出现 `abort at "Si5351 not found ..."`，需要确认入座测试是否同一版仍走致命分支。一次干净的 NAK（`ESP_ERR_NOT_FOUND`）说明总线空闲为高、无人 ACK；如果总线被钳低，ESP-IDF 探测会返回 `ESP_ERR_TIMEOUT`（stock 表中为 `UU`）。作者计划记录的每地址返回码与 G38/G39 空闲电平正是区分两者的关键数据。

## 关键证据

- STM32 固件：`Core/Src/i2c.c:38-84`、`Core/Src/main.c:384-408,487-500`、`Core/Src/i2c_ex.c:85-125`
- stock xiaozhi：`main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc:29-33,555-674,855-865`
- ESP-IDF 5.5.5：`components/esp_driver_i2c/i2c_master.c:1387-1408`（NAK→`ESP_ERR_NOT_FOUND`，timeout→`ESP_ERR_TIMEOUT`）；`components/esp_system/include/esp_system.h:24-40`（`ESP_RST_USB = 11`）
- 本地 Device Service 设备列表（只读）：45 个 profile，含 `atoms3r`（simulated/display）；无 Voice Pyramid 底座 profile，也无 STM32G030/ES8311/ES7210/AW87559/Si5351 或音频轨模型

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/stm32-clamp-and-stock-probe.md`：源码行号与行为摘要
- `patches/`、`code/`：不适用（只读核对，未修改任何仓库）

## 未覆盖项

- 实机验证：`NOT RUN`（本机无 Voice Pyramid + AtomS3R 实物；无法测量 G38/G39 电平或复现作者固件的全 NAK）。
- 虚拟设备验证：`NOT RUN`（`atoms3r` profile 未建模 Voice Pyramid 底座外设/电源轨，无法执行该 I2C 路径）。
- 作者入座全 NAK 的根因仍未定位；等待每地址原始返回码、G38/G39 空闲电平、I2C 端口/引脚/地址宽度确认及同机 stock 扫描日志。

## 已发布回复

- <https://github.com/m5stack/M5_Hardware/issues/24#issuecomment-8193876739>
  （1 条，英文，仅回答本轮新增的 STM32 总线钳位与 stock 探测日志问题；issue 仍 OPEN，未 close、未 push 外部仓库、未改他人仓库）
