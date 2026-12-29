# M5_Hardware #24 stock 同机全 NAK 后的 STM32 地址恢复与其他芯片地址持久性核对

## 背景

作者在同一入座单元上烧录出厂 stock 镜像后，Atom 屏幕显示 warning triangle + `Echo base not connected`，对应 stock `CheckPyramidConnection()` 的未连接错误界面，说明 stock 的 `I2cDetect()` 同样没有发现五个底座地址。作者据此重新判断：入座全 NAK 是当前板+底座状态，可能来自硬件/状态（底座触点、锁存、卡死从机或 STM32 地址被写入 `0xFF` 持久化），并提出三个问题：

1. STM32 `0xFF` 地址若被改过，有无恢复默认 `0x1A` 的办法？
2. ES8311/ES7210/AW87559/Si5351 是否也有类似地址持久化寄存器？
3. 底座侧有无复位/恢复流程（按钮或断电时序）清除锁存的 I2C 从机状态？

## 核对结果

### 1. STM32 地址存储与恢复

STM32 固件把从机地址保存在内部 Flash 第 15 页首字节（`0x08007800`）：

- `myflash.h:22-27` 定义 `STM32G0xx_FLASH_PAGE15_STARTADDR = 0x08000000 + 15*0x800 = 0x08007800`，`I2C_ADDR = 页首 + 0`。
- 启动时 `echo_pyramid_init()`（`main.c:133-139`）读取该字节；若为擦除态 `0xFF`，使用默认 `0x1A` 并写回 Flash；否则使用存储值。
- 收到 `[0xFF, addr]` 且 `addr` 在 `0x08–0x77` 时，`main.c:226-232` 更新 `i2c_addr_reg`、调用 `set_i2c_addr()` 写 Flash，再调用 `user_i2c_init()` 立即切换 I2C2 OwnAddress1 与软件地址匹配（`i2c.c:139,149`）。
- `myflash.c:113-130` 的写流程实际擦除并编程第 15 页；因此掉电不会清除，重新上电仍按存储值启动。
- ESP32 的 NVS/刷写不会触碰该页；两者的存储完全分离。

恢复路径：

- **I2C 路径（地址仍可寻址）**：只读扫描 `0x08–0x77`，读取寄存器 `0xFE`（固件版本应为 `0x02`）或 `0xFF`（当前地址）识别出 STM32，然后向该地址写两字节 `[0xFF, 0x1A]`；之后确认 `0x1A` ACK 且 `0xFF` 读回 `0x1A`。不要向总线上每个地址盲写 `0xFF`，以免误写其他芯片寄存器。
- **SWD 路径（总线不可寻址）**：Voice Pyramid 有 `J3 ISP` 5-pin（pin1 `SYS_3V3`、pin2 `SWCLK`、pin3 `SWDIO`、pin4 `RST`、pin5 `GND`）连接 STM32 SWD。用 ST-LINK 擦除第 15 页使其回到 `0xFF`（下次启动回落 `0x1A`），或重刷官方 STM32 镜像。
- 官方驱动 `STM32Ctrl::setI2CAddress()`（`STM32Ctrl.cpp:170-177`）存在，但正常初始化只调用 `resetSpeaker()` 写 `0xA0=1`，不会写 `0xFF`；stock 也没有写地址流程。
- `0xFD=1` 只触发 `NVIC_SystemReset()`，不清 Flash，也不恢复地址；底座无用户复位按键，STM32 NRST 只到 J3 pin4。STM32 固件的 I2C 超时分支（`main.c:448-455`）只 DeInit/重新初始化 I2C2。

### 2. 其他四颗芯片的地址来源

| 芯片 | 本板 7-bit 地址 | 选择方式 | 软件可写/持久地址寄存器 |
| --- | --- | --- | --- |
| ES8311 | `0x18` | `CE` 引脚接 GND；CE 高为 `0x19`（原理图标注） | 无 |
| ES7210 | `0x40` | `AD1/AD0` 均接 GND；地址高位固定、低两位由 AD 引脚组合 | 无 |
| AW87559 | `0x5B` | 器件/板级电阻 strap（原理图标注 `0x5B`；驱动头注释固定地址） | 无（寄存器表只有 ID/控制/AGC/boost 等） |
| Si5351A-B-GTR | `0x60` | 器件/板级固定地址（原理图标注 `0x60`） | 无 |

这些芯片的地址由封装引脚/板上 strap 决定，没有像 STM32 自定义固件那样的“写一个寄存器即改地址并写入 Flash、跨掉电保持”的路径。掉电只复位它们的易失配置寄存器，不会改变其硬件 strap 地址。

### 3. 当前全 NAK 与 0xFF 假设的关系

- 0xFF 只移动 STM32 一个从机；ES8311/ES7210/AW87559/Si5351 仍应分别在 `0x18/0x40/0x5B/0x60` ACK。
- 当前入座扫描中五个地址全部 `ESP_ERR_NOT_FOUND`（干净 NAK），因此“STM32 地址被改到别处”最多只能解释 STM32 缺失，不能解释另外四个固定地址也缺失。
- 底座无用户复位按键；断电可清除从机易失状态，但不能清除 STM32 Flash 地址 byte。刷 ESP32 stock 镜像或擦 ESP32 NVS 同样不会清除它。
- 既然 stock 自己也在同机显示未连接界面，下一步应把重点放回板+底座共享通路/供电/接触：
  1. 确认本次 stock 报错观察时 Atom USB-C 已断开、仅由 Pyramid 供电（之前“stock 正常入座”是单电源；若本次仍接着 USB-C，需先排除双供电混淆）。
  2. 全断电后重新入座，检查 J5 12-pin 板对板连接器接触与引脚状态。
  3. 底座侧量 `MAIN_3V3/SYS_3V3`、`USB_5V`、`AUDIO_VDD` 是否存在，SDA/SCL 对 Atom 侧是否导通、空闲电平是否被拉低。
  4. 用第二块 AtomS3R 或第二个 Pyramid 交叉替换，隔离故障在 Atom 还是底座。

## 证据等级与限制

- 证据等级：`code-level verification`（STM32 内置固件、官方驱动、Voice Pyramid 原理图、stock xiaozhi 源码）；作者屏幕报错为作者实测观察，本机未复现。
- 硬件验证：`NOT RUN`（本机无 AtomS3R + Voice Pyramid）。
- 虚拟设备验证：`NOT RUN`：本地 Device Service `/api/v1/devices` 返回 45 个 profile，含 `atoms3r`（esp32sim simulated/display），但没有 Voice Pyramid 底座、STM32/AW87559/ES8311/ES7210/Si5351 或音频轨模型，无法执行该 I2C 路径。
- 入座全 NAK 根因仍未定位；STM32 地址当前值、底座供电与 J5 通断需实机确认。

## 评审边界

只读处理：未关闭 issue、未 push 上游、未修改他人仓库；仅在工作记录仓库归档并发布一条英文评论。
