# 报告：U233 编码器输入上拉与 5V 容忍核查

## 1. 背景

外部用户 tgarsiel 在 `m5stack/M5Unit-EncoderMotor-Driver` 开 issue #1，询问 U233
（Unit 4EncoderMotor Driver）能否直接接 Adafruit 4639 N20 编码电机。用户已向 Adafruit
确认编码器 A/B 为开漏输出，并在 U233 原理图上找不到编码器输入的外部上拉，提出四个问题：

1. STM32 固件是否对全部 8 个编码器输入使能内部上拉？
2. 开漏编码器是否无需外部元件即可支持？
3. 四路编码器通道是否都 5V 容忍？
4. 若需外部上拉，推荐电压与阻值？

条目当时 OPEN、0 条评论、无 m5stack 组织成员回复，作者为外部用户，属于需要回复的条目。

## 2. 取证方法与证据等级

没有 U233 实机，也没有开漏编码器可以接到实机上；本机 Device Service 也没有 U233 / 编码器
电机型号。编码器前端位于单元内部的 STM32F030C8T6，而不是 ESP32 主机侧，虚拟 ESP32 板无法
观察其 GPIO 配置。因此本条只能做 **code-level verification**：

- 内部固件源码 `m5stack/M5Unit-EncoderMotor-Driver-Internal-FW` @
  `df428986c8fd3e9743257e4bd603d693adc262fe`；
- U233 官方原理图 `4Encoder_2026_07_08_10_46_52.pdf`；
- STM32F030C8T6 数据手册 DocID024849 Rev 1。

hardware validation 与 virtual-device validation 均 `NOT RUN`，原因见第 6 节。

## 3. 原理图事实

### 3.1 编码器信号路径

8 条 `E1_A` … `E4_B` 网络与 8 条 `MCU_ENC_M1A` … `MCU_ENC_M4B` 网络之间各有一颗 1 kΩ
串联电阻（R15、R18–R24），没有从 E 网络到 `MCU_3V3`、`BUS_5V` 或 GND 的电阻。也就是说
U233 板上确实没有编码器输入上拉，用户的观察成立。

MCU 侧引脚（`main.h`）：

| 通道 | A 相 | B 相 | 接头 |
| --- | --- | --- | --- |
| M1 | PA6 | PA7 | J5 |
| M2 | PA4 | PA5 | J6 |
| M3 | PB7 | PB6 | J7 |
| M4 | PB9 | PB8 | J8 |

### 3.2 电机接头

J5–J8 为 PH2.0-6P：pin 6 `E*_A`、pin 5 `E*_B`、pin 4 `BUS_5V`、pin 3 GND、pin 2 `M*-`、
pin 1 `M*+`。接头只引出 5V，不引出 3.3V；板上的 3.3V 来自 U5（TPAP7343D-33FS4），
`MCU_3V3` 网络上可见 C29（1 µF）。

## 4. 固件事实

### 4.1 初始化顺序

`main.c` 的启动顺序是 `MX_GPIO_Init()` → `init_flash_data()`（读回持久化的编码器模式）→
`user_gpio_init()`（按模式重新配置上拉）。编码器模式改变时，`pt_task.c:156-158` 直接
`HAL_NVIC_SystemReset()`，重启后由 `user_gpio_init()` 重新应用配置。因此最终生效的是
`user_gpio_init()` 里的配置。

### 4.2 只有 4/8 输入启用内部上拉

默认 AB 模式（`encoder_ab_mode == 0`，与枚举 `M5_UNIT_ENCODER_MOTOR_ENCODER_AB = 0` 对应）：

- M1A PA6：`LL_GPIO_PULL_UP`（`gpio.c:286`），M1B PA7：`LL_GPIO_PULL_NO`（`:294`）
- M2A PA4：`LL_GPIO_PULL_UP`（`:307`），M2B PA5：`LL_GPIO_PULL_NO`（`:315`）
- M3A PB7：`LL_GPIO_PULL_UP`（`:328`），M3B PB6：`LL_GPIO_PULL_NO`（`:336`）
- M4A PB9：`LL_GPIO_PULL_UP`（`:349`），M4B PB8：`LL_GPIO_PULL_NO`（`:357`）

BA 模式（`encoder_ab_mode == 1`）把角色对调：B 相上拉（`:371`、`:392`、`:413`、`:434`），
A 相 `LL_GPIO_PULL_NO`（`:379`、`:400`、`:421`、`:442`）。两种模式都只有 4 路内部上拉，
而且上拉的那一路正是 EXTI 中断输入。

### 4.3 未上拉的一相是判方向输入

`InterruptMotorEncoder()`（`motorencoder.c:84-160`）在 EXTI 中断里先抓取 `GPIOA->IDR` /
`GPIOB->IDR`，再用另一相电平与中断相电平做 XOR，决定 `+1` / `-1`：

- AB 模式：中断在 A 相，读 B 相（`:89-123`）；
- BA 模式：中断在 B 相，读 A 相（`:130-158`）。

开漏编码器的输出高电平完全依赖上拉。未上拉的那一相在编码器截止时浮空，IDR 读到的值不确定，
方向就可能随机，位置随之漂移；计数边沿仍然会来，所以现象不是“完全没数”，而是“数在动、方向
不可信”。这比单纯的“不支持”更难排查，需要在回复里讲清楚。

### 4.4 5V 容忍

STM32F030C8T6 datasheet Table 11：

- PA4、PA5、PA6、PA7：`TTa` —— 3.3V 容忍、直连 ADC；
- PB6、PB7、PB8、PB9：`FTf` —— 5V 容忍、FM+ capable。

Table 15 绝对最大输入：`TTa` 为 4.0V；`FT` / `FTf` 为 VDD+4.0V。因此在 VDD=3.3V 时，
通道 1/2 不是 5V 容忍，通道 3/4 的引脚类型是 5V 容忍。

Table 44 还有一条限制：RPU 典型 40 kΩ（25–55 kΩ），且 note 3 明确“要把引脚保持在高于
VDD+0.3V，必须关闭内部上拉/下拉”。固件在中断相上保持内部上拉，所以即使通道 3/4 的引脚
类型是 FTf，5V 高电平也不在数据手册条件内；要接 5V 推挽或 5V 上拉，必须先关掉该上拉
（需要改固件），而通道 1/2 无论是否关上拉都超过 4.0V 绝对最大值。

### 4.5 开漏 + 3.3V 上拉是可行组合

开漏输出只下拉、不驱动高电平，因此引脚高电平由上拉电源决定，而不是由编码器 VCC 决定。
编码器可以由接头的 5V 供电，上拉到 3.3V，MCU 看到的就是 3.3V 逻辑；这对四路都成立。
推荐 4.7 kΩ–10 kΩ 到 `MCU_3V3`，至少补齐 4 路未上拉输入，8 路都加也可以改善上升沿。
接头不引出 3.3V，需要从板上 `MCU_3V3`（如 C29 处）取，或外部供 3.3V。

如果编码器板自带上拉到 5V，则通道 1/2 会看到 5V，超绝对最大值；通道 3/4 也会与内部上拉
冲突。此时不能简单再并 3.3V 上拉（会形成 5V/3.3V 分压），应先确认编码器板的上拉电源。

## 5. 回复要点

回复用英文，逐条回答四个问题，明确证据等级 `code-level verification`，并列出 hardware /
virtual-device `NOT RUN` 的原因；同时指出文档缺口，并给出一条产品侧可选的改进（把每个通道
第二相也配置成内部上拉，即可让 3.3V 开漏编码器免外部元件工作）。

## 6. 未覆盖项

- **hardware validation `NOT RUN`**：没有 U233 实机与开漏编码器，未测量内部上拉实际阻值、
  边沿、通道 1/2 在 5V 下的钳位与注入电流。
- **virtual-device validation `NOT RUN`**：本机 Device Service 实时清单 45 个型号中没有
  U233 / 编码器电机；编码器前端在 STM32 上，ESP32 虚拟设备无法观察。
- **编码器板自带上拉未确认**：没有 Adafruit 4639 编码器板原理图，回复按“无自带上拉”给建议
  并提示先核对。
- **实机固件版本未核对**：只看了内部固件仓库 `main` 的 `df42898`，没有读实机
  `getFirmwareVersion()`。
- **BA 模式只做了源码核对**：没有实机验证模式切换后的中断与上拉实际状态。

## 7. 复现方式（源码侧）

```bash
git clone https://github.com/m5stack/M5Unit-EncoderMotor-Driver-Internal-FW
cd M5Unit-EncoderMotor-Driver-Internal-FW
git checkout df428986c8fd3e9743257e4bd603d693adc262fe
sed -n '280,358p' Unit-4EncoderMotor-Driver/code/APP/Core/Src/gpio.c   # AB
sed -n '365,443p' Unit-4EncoderMotor-Driver/code/APP/Core/Src/gpio.c   # BA
sed -n '84,160p'  Unit-4EncoderMotor-Driver/code/APP/Core/myfiles/motorencoder.c
```

原理图与数据手册链接见 issue 正文与 `evidence/schematic-notes.md`、
`evidence/datasheet-pin-types.md`。

如果要闭合实机侧，最小验证是：给 U233 接一个无自带上拉的开漏编码器，在通道 1（PA6/PA7）
上先用外部 4.7 kΩ 上拉到 3.3V，手动正反转，读 `getEncoder()`；再把上拉去掉重复一次，
观察方向是否变得不可重复。另一条路径是用 SWD 读 `GPIOA->PUPDR` / `GPIOB->PUPDR`，
直接确认 8 个引脚的 pull 位。
