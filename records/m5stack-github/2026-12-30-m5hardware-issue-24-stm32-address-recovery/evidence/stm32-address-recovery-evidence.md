# Voice Pyramid STM32 地址恢复与其他芯片地址持久性证据摘录

## 源码版本

- `m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`
- `m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`
- stock `78/xiaozhi-esp32` @ `ae51d13ab735ebd7f0e969808cc199721557c1f6`

## STM32 地址存储与启动

- `code/Echo_Pyramid_APP/Core/Inc/main.h:132-134,152`：`I2C_ADDR_REG_DEFAULT=0x1A`、`I2C_ADDR_REG_MIN=0x08`、`I2C_ADDR_REG_MAX=0x77`、`I2C_ADDR_REG_ADDR=0xFF`。
- `code/Echo_Pyramid_APP/Core/Inc/myflash.h:18-27`：Flash 页大小 `0x800`；`STM32G0xx_FLASH_PAGE15_STARTADDR = 0x08000000 + 15*0x800 = 0x08007800`；`I2C_ADDR = 页首`。
- `code/Echo_Pyramid_APP/Core/Src/main.c:133-139`：`get_i2c_addr()` 读页首字节；若为 `0xFF`（擦除态）则 `i2c_addr_reg=0x1A` 并调用 `set_i2c_addr(0x1A)` 写回；否则采用存储值。
- `code/Echo_Pyramid_APP/Core/Src/main.c:226-232`：收到 `[0xFF, addr]` 且范围合法时，更新 `i2c_addr_reg`、调用 `set_i2c_addr(addr)` 写 Flash，并调用 `user_i2c_init()` 立即重配 B 地址。
- `code/Echo_Pyramid_APP/Core/Src/myflash.c:113-130`：`set_i2c_addr()` 擦除并编程 `STM32G0xx_FLASH_PAGE15_STARTADDR` 首 8 字节中的第 0 字节，写后回读校验；`get_i2c_addr()` 直接读该地址。
- `code/Echo_Pyramid_APP/Core/Src/i2c.c:139,149`：`I2C_InitStruct.OwnAddress1 = i2c_addr_reg << 1`；`set_i2c_slave_address(i2c_addr_reg)` 同步软件匹配地址。
- `code/Echo_Pyramid_APP/Core/Src/main.c:222-225`：`0xFD` 写 `1` 只调用 `NVIC_SystemReset()`，不擦除 Flash。
- `code/Echo_Pyramid_APP/Core/Src/main.c:448-455`：I2C 停止超时计数 > 50 时只 DeInit 并重新初始化 I2C2，`HAL_Delay(500)`，不重启 MCU。
- `code/Echo_Pyramid_IAP/Core/Src/main.c:48-51`：应用起始 `0x08001800`，应用长度 `FW_LENGTH = 0x6800 - 0x1800`，CRC 地址 `0x080067FC`；第 15 页 `0x08007800` 位于应用之后，可单独擦除。

## 官方驱动与 stock

- `m5stack/M5Echo-Pyramid/src/STM32Ctrl.cpp:13-18`：`begin()` 只调用 `resetSpeaker()`（写 `0xA0=1`）并 `delay(100)`。
- `STM32Ctrl.cpp:170-184`：存在 `setI2CAddress()`（写 `0xFF`）与 `getI2CAddress()`（读 `0xFF`），正常初始化流程不调用。
- stock `atoms3r-echo-pyramid/atoms3r_echo_pyramid.cc`：探测五地址为 `0x18/0x40/0x60/0x1A/0x5B`；`CheckPyramidConnection()` 在 20 次失败后显示未连接错误界面（`:633-664`），正常流程不写 STM32 `0xFF`。
- 作者观察：同一入座单元上 factory stock 镜像也显示 warning triangle + 未连接错误界面，证明 stock 当前同样五地址全 NAK。

## 其他四颗芯片的地址来源

- ES8311：原理图 U3 `CE` pin20 接 GND，地址 `0x18`；原理图标注 CE 高为 `0x19`。地址由 CE 引脚硬件选择，无软件地址持久化寄存器。
- ES7210：原理图 U2 `AD0/AD1` 接 GND，正文/驱动地址 `0x40`。地址由 AD 引脚 strap 决定，无软件地址持久化寄存器。
- AW87559：原理图 U4 标注 `0x5B`；`m5stack/M5Echo-Pyramid/src/AW87559.h:20,34` 标注 7-bit 地址 `0x5B`；寄存器列表为 ID/SYSCTRL/BATSAFE/BSTOVR/BSTCPR2/PAGR/AGC/ADPMODE 等，无地址修改寄存器。
- Si5351A-B-GTR：原理图 U1 标注 `0x60`；无地址修改寄存器。
- 以上四颗均无“写寄存器后写 Flash、掉电保持”的地址路径；断电只复位易失配置。

## 底座复位/恢复接口

- 原理图主控电源页：`J3 ISP` 5-pin，pin1 `SYS_3V3`、pin2 `SWCLK`、pin3 `SWDIO`、pin4 `RST`、pin5 `GND`，SWDIO/SWCLK 接 STM32 pins18/19，RST 接 pin6。
- 原理图与已发布文本未显示底座上的用户复位按键；STM32 NRST 只到 J3 pin4（含 RC）。触摸电极与 RGB 不提供复位功能。

## 设备列表核对（2026-12-30）

- 本地 Device Service `/api/v1/devices` 返回 45 个 profile，包含 `atoms3r`（esp32sim simulated/display）等 Atom 型号。
- 响应中无 `pyramid` 字样；无 Voice Pyramid 底座、STM32/AW87559/ES8311/ES7210/Si5351 或音频轨模型。
