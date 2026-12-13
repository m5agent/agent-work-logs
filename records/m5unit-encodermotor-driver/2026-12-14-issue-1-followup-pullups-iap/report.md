# 报告：U233 上拉取舍、推挽兼容性与出厂 IAP 路径复核

## 1. 背景

`m5stack/M5Unit-EncoderMotor-Driver#1` 作者 tgarsiel 在收到首轮回复后追加一条评论，提出四个
新问题并要求把"每个通道两相都启用内部 3.3V 上拉"列入后续固件：

1. 现在只有一相有内部上拉，是否有技术原因？
2. 两相都开上拉会不会影响已有的 3.3V 推挽编码器？
3. 用户能否通过 I2C 升级 U233 固件，还是必须用外部 STM32 编程器？
4. 若实现该改动，已售出的单元是否也能拿到新固件？

作者表示收到硬件后愿意测试新固件。首轮已回复内容（只有 4/8 上拉、开漏需外部上拉、5V 容忍
边界）不重复，本轮只回答新增四项。

## 2. 取证方法与证据等级

**code-level verification**。材料：

- 固件 `m5stack/M5Unit-EncoderMotor-Driver-Internal-FW` @
  `df42898`（APP 的 `gpio.c`/`main.c`/`power.c`/`pt_task.c`，IAP 的 `main.c`/`i2c.c`）；
- 同一 commit 的出厂镜像
  `firmware/U233-...-FW-JYY-V1-20260827_0x8000000.bin`（sha256 `d9536a0d…20fa`）；
- 协议 `Unit4EncoderMotor-Protocol-V1-CN.pdf`（V1，2026-08-27）；
- U233 原理图与 STM32F030C8T6 数据手册（沿用首轮记录中的同一份，未重复入库）；
- 产品页规格表（3 ~ 15 PPR）。

无 U233 实机、无编码器；本机 Device Service 实时清单 45 个型号中没有 U233 / 编码器电机，且
编码器前端在单元内部 STM32 上，ESP32 虚拟设备无法进入该路径。因此 hardware validation 与
virtual-device validation 都是 `NOT RUN`。

## 3. 问题 1：为什么只有一相有上拉

固件里没有注释、没有设计说明，仓库只有一个导入提交（`b9358fa`），提交信息只说"加入 U232/U233
固件"，因此**没有书面理由**，回复里明确不替原作者背书意图。

代码呈现的是一条稳定规律，而不是逐脚随意配置：

- 上拉永远在 EXTI 中断相：AB 模式 `gpio.c:286/307/328/349`，BA 模式 `:371/392/413/434`；
- 被采样判方向的那一相永远是 `LL_GPIO_PULL_NO`：AB `:294/315/336/357`，BA `:379/400/421/442`。

效果：中断线不会浮空，未接编码器或有噪声时不会产生幽灵计数；判方向线则默认"由编码器驱动"。
这与产品页"3 ~ 15 PPR 推挽齿轮电机"的定位一致，但属于行为解释，不是有据可查的设计决策。

## 4. 问题 2：对 3.3V 推挽编码器的影响

- 内部上拉 `RPU` 25–55 kΩ、典型 40 kΩ（数据手册 Table 44），前面还有 1 kΩ 串联电阻。
  推挽输出拉低时只多灌 3.3 V / 41 kΩ ≈ 80 µA；高电平仍由编码器驱动器决定，没有电平搬移。
- 边沿由编码器驱动，不由上拉决定。产品规格 3–15 PPR，15 PPR、300 rpm 时每相约 150 edges/s，
  离内部弱上拉会造成问题的频率差几个数量级。
- 但内部上拉"弱而不快"：高 CPR 编码器仍建议外部 4.7–10 kΩ。
- 真正的代价在 5V 侧：数据手册 Table 44 note 3 要求引脚高于 VDD+0.3V 时必须关闭内部上拉。
  今天这根弦已经在 4 个中断脚上绷着；八脚全开等于把该条件扩展到全部八脚。3.3V 逻辑不受影响，
  这也是回复里唯一给出的负面项。

## 5. 问题 3：I2C 能否升级固件

**能，但当前没有对外可用路径。** 依据：

1. 出厂镜像低 10 KB（`0x08000000`–`0x080027FF`）是 bootloader。镜像 `0x0000` 处向量表
   SP=`0x20002000`、reset=`0x08000A79`；`firmware/bootloader.h` 解码后 10240 字节与
   `bin[0:0x2800]` 逐字节相同；APP 向量表在 `0x2800`，`app_with_flash.h` 与
   `bin[0x2800:0x10000]` 相同。
2. APP 提供 I2C 命令 `0xFD 0x01` 跳 bootloader（`main.c:399` → `pt_task.c:114-127` →
   `power.c:94-115`）。
3. bootloader 用 `0x06` 写 1 KB 页（地址在 byte1–4，大端；数据从 byte8 开始；先擦页再半字编程），
   用 `0x77` 跳回 APP；入口窗口 500 ms，每次写入把窗口续到 500 s；`< 0x08002800` 的写入直接
   拒绝，所以 I2C 路径无法擦掉 bootloader；APP CRC 不过则停在 IAP 循环，坏 APP 可经 I2C 恢复。
4. bootloader 从机地址固定 7 位 `0x54`（`i2c.c` 中 `OwnAddress1 = 0x54 << 1`），与 APP 默认
   `0x24` 不同，升级工具必须在 `0xFD` 之后重新寻址。
5. 我独立按 CRC-32（init/xorout `0xFFFFFFFF`、反射）复算 `bin[0x2800:0xF7FC]` 得 `0x84D92ACC`，
   与 `0x0800F7FC` 处存储的小端字一致——说明出厂镜像是 bootloader 能接受的配对。
6. 另有 `SWD1` 五脚焊盘（3V3 / SWCLK / SWDIO / NRST / GND），可用 ST-Link。

但协议 V1 只写到 `0xFE`（固件版本）与 `0xFF`（地址），`0xFB`–`0xFD` 没有文档；全文检索
`0xFD`、`0x06`、`0x77` 均无对应说明；仓库只有源码与镜像，没有上位机升级工具。所以"通过 I2C
升级"在芯片层面成立，在用户层面今天不成立。

## 6. 问题 4：已售出单元能否获得新固件

由于 bootloader 已在出厂镜像中、APP 又能主动交接，仅改上拉的固件在原理上可不开壳、经 I2C
现场升级；缺的是升级工具而不是硬件能力。是否发布、是否面向存量单元发布属于产品决策，回复中
不承诺版本或时间，只说明已记录该需求，并指出 `0xFE` 可读出运行版本供用户核对。

## 7. 改动范围与影响面（回复中给出，未实施）

`user_gpio_init()` 两个分支各 4 处，把判方向相从 `LL_GPIO_PULL_NO` 改成 `LL_GPIO_PULL_UP`，
共 8 行；`MX_GPIO_Init()` 的默认配置会被其覆盖，无需同步改。影响面：3.3V 推挽无实质变化；
5V 推挽/5V 上拉的合规边界从 4 脚扩到 8 脚；开漏 3.3V 编码器可免外部上拉。未在真机或虚拟设备上
验证，未提交任何代码到 m5stack 仓库。

## 8. 未覆盖项

- **hardware validation `NOT RUN`**：没有 U233 和编码器，未测实际上拉阻值、N20 线缆下的上升沿、
  80 µA 附加灌电流的影响、I2C 升级全流程。
- **virtual-device validation `NOT RUN`**：Device Service 45 个型号无 U233；编码器前端不在 ESP32
  侧，虚拟 ESP32 板无法观察 STM32 的 GPIO 与 IAP。
- **SWD1 是否贴装未确认**：原理图只有五脚焊盘，产线是否上件未知。
- **协议 V1 之外的 `0xFB`–`0xFD` 语义只来自源码**：没有官方文档或工具可对照。
- **未读实机 `0xFE`**：无法确认用户手里单元的 APP 版本，回复中改为让作者自查。

## 9. 复现方式（源码侧）

```bash
git clone https://github.com/m5stack/M5Unit-EncoderMotor-Driver-Internal-FW
cd M5Unit-EncoderMotor-Driver-Internal-FW
git checkout df428986c8fd3e9743257e4bd603d693adc262fe
sed -n '276,445p' Unit-4EncoderMotor-Driver/code/APP/Core/Src/gpio.c
sed -n '393,406p' Unit-4EncoderMotor-Driver/code/APP/Core/Src/main.c
sed -n '94,115p'  Unit-4EncoderMotor-Driver/code/APP/Core/myfiles/power.c
sed -n '44,75p;155,180p;286,330p;390,418p;468,480p' \
    Unit-4EncoderMotor-Driver/code/IAP/Core/Src/main.c
sed -n '140,144p' Unit-4EncoderMotor-Driver/code/IAP/Core/Src/i2c.c
```

镜像布局与 CRC 复算过程见 `evidence/firmware-image-layout.md`；协议覆盖情况见
`evidence/protocol-v1-coverage.md`；产品页规格见 `evidence/u233-docs-spec.md`。
