# M5_Hardware #24 Voice Pyramid 入座后底座 I2C 全 NAK 分析报告

## 背景

- 来源：https://github.com/m5stack/M5_Hardware/issues/24（作者 Yalaha-Technical，英文条目）
- 作者新证据：入座供电金字塔后静态电流 1.0–1.2 W、屏幕黑、按键一次绿灯闪；NVS 检查点显示上次启动到达 CKPT 3（probe done），probe mask 0（STM32 0x1A、ES7210 0x40、AW87559 0x5B、ES8311 0x18 均 NAK），没有 CKPT 4+（Si5351 初始化）；同一固件脱座 USB 启动全部通过。
- 新增四问：STM32 是否在自身启动期间占住 I2C 总线及释放时间；I2C 上拉在 Atom 侧还是底座侧；factory demo 是否靠重试/延迟掩盖失败；是否有座位检测 GPIO。

## 结论

1. STM32 不占总线：PA11/PA12 复位为高阻，`MX_I2C2_Init()` 之后才是 AF6 开漏+内部上拉；HSI 启动数毫秒；NRST RC（2 kΩ×4.7 µF）约 16 ms 释放，仍早于 ESP32 `app_main`。从机开启 clock stretching，访问忙时可能拉低 SCL，但不会使其他四个从机 NAK。
2. 上拉在 Pyramid 侧（R22/R23 4.7 kΩ），但接 `MAIN_3V3` = AtomS3R 3V3 引脚；ESP32 运行期间必已上电，不存在上拉使能晚于探测的情况。stock xiaozhi 另开 ESP32 内部上拉。
3. Factory demo 在 `InitializeI2c()` 后立即探测，但会：整表扫描（probe 固定 100 kHz）、20×250 ms 重试、失败后停留在屏幕错误页并每 1 s 轮询、重连后重启；只有五个设备全部 ACK 后才初始化 Si5351/STM32/AW87559。设备句柄之后用 400 kHz。
4. 无座位检测 GPIO；在位只能通过 I2C ACK 判断。

根因分析：四个 NAK 从机跨 `AUDIO_VDD`、`USB_5V`、`SYS_3V3` 三个电源域，且上拉轨有效，指向共享总线/主机 I2C 配置或探测时序问题。`CKPT 3` 后无 `CKPT 4` 与“probe mask 0 仍进入 Si5351 初始化、首笔 I2C 写失败触发 abort/复位循环或阻塞”相符；1.0–1.2 W 稳态与黑屏不能排除静默复位循环，需记录 reset reason/panic。作者所述脱座 probe mask 非零与底座芯片不在位矛盾，需确认 mask 定义与总线地址。

## 验证与命令

- 读取 issue 正文与 6 条评论（`gh issue view 24 --repo m5stack/M5_Hardware --json ...`），确认最新评论为作者新增数据，m5agent 尚未回复此轮。
- 下载官方原理图 PDF（`https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1214/sche_ECHOPyramid.pdf`，3 页）并核对第 1/2 页网络；核对官方文档 Power Supply Note。
- 读取本地只读 clone：`/tmp/pyramid-fw`（STM32 固件 @ `0cef572`）、`/tmp/m5echo-pyramid`（Arduino/IDF 库 @ `773d837`）、`/tmp/xiaozhi`（stock @ `ae51d13`）、ESP-IDF 5.5.5 `i2c_master.c`。
- 查询本地 Device Service `/api/v1/devices`：45 个 profile，无 Voice Pyramid 底座或相关芯片/电源轨模型；`atoms3r` 存在（simulated/display）但无法覆盖底座 I2C。

## 证据

- 原理图第 2 页：`MAIN_3V3` 接 U8 pin9（AtomS3R 3V3）和 J4 pin3；R22/R23 4.7 kΩ 上拉到 `MAIN_3V3`；J5 pin3 `SYS_3V3`；STM32 VDD 接 `SYS_3V3`；R17 2 kΩ/C55 4.7 µF 接 `NRST`。
- STM32：`i2c.c:39-84` 配置 PA11/PA12 AF6 开漏与内部上拉、`LL_I2C_EnableClockStretching`；`main.c:384-408` 启动顺序；`main.c:475-505` HSI+PLL。
- stock xiaozhi：`atoms3r_echo_pyramid.cc:32-33`（20×250 ms）、`:555-573`（I2C_NUM_1、G38/G39、内部上拉）、`:576-631`（探测与重试）、`:633-665`（未连接错误页与轮询）、`:856-865`（顺序）；`i2c_device.cc:14`（400 kHz）。
- ESP-IDF：`i2c_master.c:1387-1400`（probe 强制 100 kHz，20 ms SCL timeout；返回 NOT_FOUND 或 TIMEOUT）。

## 未覆盖项与边界

- 实机 NOT RUN：无 Voice Pyramid + AtomS3R 实物。
- 虚拟设备 NOT RUN：本地 Device Service 无该底座/芯片/音频轨模型。
- 作者固件 I2C 配置、探测原始错误码、reset reason/panic 未提供；根因未定位。
- 未修改任何仓库，未关闭 issue，未向目标仓库 push；仅发布一条英文评论。
