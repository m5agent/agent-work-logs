# M5_Hardware #24 Voice Pyramid STM32 总线钳位与 stock 探测日志核对报告

## 背景

- 来源：https://github.com/m5stack/M5_Hardware/issues/24（作者 Yalaha-Technical，英文条目）
- 最新评论（`2026-12-29T17:19:51Z`）新数据：
  - 作者确认此前脱座 probe mask 非零来自旧构建的错误地址，修正五个地址后脱座 mask 为 0；该疑点已在其侧关闭。
  - 带 20×250 ms 重试的构建：脱座与入座都在 CKPT 2（I2C bus up）之后耗尽 20 次探测且 mask 0；入座稳态 1–1.2 W、黑屏、按键绿灯闪；同机 stock demo 正常；USB 启动 reset reason 11。
- 新增两个问题：
  1. 是否有可能是 Pyramid STM32 在自身启动窗口把 SDA/SCL 驱动为低（例如处于复位且钳住总线），使 5 秒重试也看不到 codec？
  2. stock demo 是否记录失败的底座探测，还是根本不检查？

## 结论

1. **STM32 不会钳住 SDA/SCL。** PA11/PA12（I2C2 SCL/SDA）在 `MX_I2C2_Init()` 前保持复位态高阻；`MX_I2C2_Init()` 在 `HAL_Init → SystemClock_Config → MX_GPIO_Init` 之后才把两脚配为 AF6 开漏 + 内部上拉并初始化 I2C2。应用固件没有在 I2C 事务之外驱动这两脚为低，也没有 GPIO 总线恢复序列；中断里的超时分支只做 `LL_I2C_DeInit`/`user_i2c_init`，仍回到 AF 开漏 + 上拉。即使 STM32 被外部按在复位里，其引脚也是高阻，不会拉低总线。STM32 用 HSI+PLL、无外部晶振，启动窗口为毫秒级；作为 I2C 从机，它只会在被寻址匹配 `0x1A` 后拉伸 SCL，既不能提前钳住总线，也不能阻止其余四个从机应答。5 秒重试窗口远大于其启动时间，因此“启动窗口钳死总线”不成立。
2. **stock demo 确实检查、打印并记录失败探测。** `I2cDetect()` 扫描 `0x00–0x7F`，逐地址 `i2c_master_probe(..., 200 ms)`，并通过 `printf` 打印整张地址表（ACK 显示地址、`ESP_ERR_TIMEOUT` 显示 `UU`、NAK 显示 `--`）；只有 ES8311 `0x18`、ES7210 `0x40`、Si5351 `0x60`、STM32 `0x1A`、AW87559 `0x5B` 全部 ACK 才置连接成功。`WaitForPyramidConnection()` 重试 20 次 × 250 ms，每次失败调用 `ESP_LOGW("Echo Pyramid not ready, retrying ...")`；20 次仍失败后 `CheckPyramidConnection()` 初始化屏幕、显示 “Echo Pyramid not connected”，并每秒 `ESP_LOGE("Echo Pyramid is disconnected")` 后重扫，直到重连并重启。只有连接成功后才执行 `InitializePyramidDevices()`（Si5351/STM32/AW87559）。因此 stock 不会静默忽略失败探测；如果它在同机入座时看到全 NAK，会显示错误页并持续报错，而不会正常启动音频。
3. **对作者新数据的补充判断：**
   - 脱座 mask 0 解释了此前非零 mask 的矛盾，该 loose end 已关闭。
   - `reset reason 11` 在 ESP-IDF 中是 `ESP_RST_USB`，只描述那次 USB 启动，不能说明入座启动是如何结束的。
   - 脱座日志仍出现 `abort at "Si5351 not found — codec chips missing; audio cannot start"`；若入座测试使用同一版，则 CKPT 3 后没有 CKPT 4 与该 abort/重启相符，不能据此推断总线被钳位。需要确认入座测试是否已包含“I2C 错误非致命、继续启动”的改动。
   - 干净 NAK 与总线钳位的区别：`i2c_master_probe` 在 NAK 时返回 `ESP_ERR_NOT_FOUND`，在 SCL/SDA 被拉低超时时返回 `ESP_ERR_TIMEOUT`（并打印 probe device timeout 日志）。作者计划的每地址返回码与 G38/G39 空闲电平将直接区分主机/配置问题与物理钳位。

## 验证与命令

- 读取 issue 正文与全部评论（`gh issue view 24 --repo m5stack/M5_Hardware --json ...`），确认最新评论为作者新评论，m5agent 尚未回复此轮。
- 只读检查本地源码：
  - `/tmp/pyramid-fw`（`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`）：`Echo_Pyramid_APP/Core/Src/i2c.c`、`main.c`、`i2c_ex.c`。
  - `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6` 的 `main/boards/m5stack/atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc`。
  - ESP-IDF 5.5.5 `components/esp_driver_i2c/i2c_master.c` 与 `components/esp_system/include/esp_system.h`。
- 只读查询本地 Device Service 设备列表：45 个 profile，`atoms3r` 为 esp32sim simulated/display，无 Voice Pyramid 底座或相关芯片/电源轨模型。
- 未修改任何上游仓库，未关闭 issue，未 push 外部仓库。

## 证据

- `Core/Src/i2c.c:38-57`：PA11/PA12 配置为 AF6、开漏、内部上拉；`:72-84`：I2C2 从机地址 `0x1A << 1`、开 clock stretching。
- `Core/Src/main.c:384-408`：`HAL_Init → SystemClock_Config → MX_GPIO_Init → MX_DMA_Init → MX_I2C2_Init → ... → user_i2c_init → i2c2_it_enable`；`:487-500`：HSI+PLL，无外部晶振。
- `Core/Src/i2c_ex.c:85-125`：中断超时分支只重初始化 I2C2；地址匹配后才处理读写/时钟拉伸；无总线拉低代码。
- `atoms3r_echo_pyramid.cc:29-33,555-674,855-865`：I2C_NUM_1 + G38/G39 + 内部上拉；全地址扫描与 `printf` 表；20×250 ms 重试与警告；未连接错误页与每秒报错轮询；仅连接后初始化外设。
- `i2c_master.c:1387-1408`：probe 固定 100 kHz、20 ms SCL timeout；ACK 错误→`ESP_ERR_NOT_FOUND`，超时→`ESP_ERR_TIMEOUT`。
- `esp_system.h:24-40`：`ESP_RST_USB` 在枚举中为第 11 项。
- Device Service 查询：45 个 profile，无 Voice Pyramid 底座模型。

## 未覆盖项与边界

- 实机 NOT RUN：无 Voice Pyramid + AtomS3R 实物，无法测量总线电平或复现作者固件。
- 虚拟设备 NOT RUN：Device Service 的 `atoms3r` profile 不含 Pyramid 底座与相关外设/电源模型，无法执行该 I2C 路径。
- 作者入座全 NAK 的根因仍未定位；需要其提供每地址返回码、G38/G39 空闲电平、I2C 端口/引脚/地址宽度及入座构建版本确认。

## 回滚与影响

- 只读核对，无代码改动；无回滚项。
