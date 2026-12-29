# M5_Hardware #24 Voice Pyramid 音频电源轨与时序核对报告

## 背景

- 来源：https://github.com/m5stack/M5_Hardware/issues/24（作者 Yalaha-Technical，英文提问）
- 现象或需求：AtomS3R 插入 Voice Pyramid 底座后，作者自定义 ESP-IDF 固件在媒体初始化阶段（si5351 → I2S → ES8311 → AW87559 → ES7210）复位；官方工厂演示固件在同一下座可正常启动。作者假设底座 STM32 在握手前关闭音频电源轨。
- 目标：回答底座 STM32 是否控制 ES8311/ES7210/AW87559 的供电使能、电源轨何时建立、是否需要延迟/握手及官方参考初始化顺序。

## 结论

- 状态：`REVIEW`（code-level verification；实机与虚拟设备 `NOT RUN`）
- 根因或关键判断：
  1. 音频电源轨不受 STM32 控制：`USB_IN` 经 U6 `AW32901FCR` 形成 `USB_5V`，U6 `nEN` 经 R21 0Ω 接地、`OVLO` 接地；`USB_5V` 经 L2 后进入 U9 `TPS7A2033PDBVR`，U9 `EN` 与 `IN` 相连，输出 `AUDIO_VDD`。U6/U9 均随 5V 输入自动使能。
  2. ES8311/ES7210 由 `AUDIO_VDD` 供电；AW87559 由 `USB_5V` 供电；SI5351 由 `SYS_3V3` 供电。
  3. STM32G030F6P6（`0x1A`）对音频链的唯一控制是 `PB7 = SPK_RST -> AW87559 RSTN`；另有 PA3 采样 `USB_5V` 分压（`ADC_CH3`）用于电压监测。
  4. STM32 上电初始化即把 `SPK_RST` 置高；Atom 向 STM32 写 `0xA0 = 0x01` 后，STM32 拉低 `SPK_RST` 100 ms 再释放为高（`SPK_RESTART_TIME = 100`）。
  5. 官方库参考顺序：`M5EchoPyramid::begin()` 依次执行 SI5351 初始化 → `initI2S()`（配置 MCLK 后 `delay(10)`）→ ES7210（0x40）→ ES8311（0x18）→ STM32 写 `0xA0=1` 并 `delay(100)` → AW87559（0x5B，先 `delay(10)` 读 ID 0x5A，再写 `0x01` 使能 SW/Boost/PA 并设置增益）。
  6. 因此“工厂固件在 Wi-Fi 配网期间等待数秒”不是电源轨建立所必需；音频芯片在底座 5V 上电后即可访问。若自定义固件仍使用 STM32 复位，只需保证 `0xA0=1` 后至少 100 ms 再访问 AW87559。
- 改动范围：只读核对；未修改任何仓库，未关闭 issue，未 push 代码。

## 证据

### 代码或配置

原理图（2025-07-28 版本，产品页公开文件）：

- 第 1 页（音频页）：ES8311 `PVDD/DVDD/AVDD` 接 `AUDIO_VDD`；ES7210 `VDDP/VDDA/VDDD` 接 `AUDIO_VDD`；SI5351 `VDD` 接 `SYS_3V3`；AW87559 `VDD` 接 `USB_5V`，`RSTN` 接 `SPK_RST`（R5 上拉到 `SYS_3V3`）；I2C 地址标注 ES8311 `0x18`、SI5351 `0x60`、AW87559 `0x5B`。
- 第 2 页（主控电源页）：U6 `AW32901FCR` 的 `nEN` 经 R21 0Ω 接地、`OVLO` 接地；U9 `TPS7A2033PDBVR` 的 `EN` 与 `IN` 相连；STM32 `PB7` 标为 `SPK_RST`，`PA3` 接 `ADC_CH3`；I2C 上拉 R22/R23 4.7K 接 `MAIN_3V3`。

官方 STM32 固件（`m5stack/M5Echo-Pyramid-Internal-FW` @ `0cef572224ff065069a60928ae99b9caf41a5495`）：

```c
// code/Echo_Pyramid_APP/Core/Src/gpio.c:51-59
LL_GPIO_SetOutputPin(SPK_RST_GPIO_Port, SPK_RST_Pin);
GPIO_InitStruct.Pin = SPK_RST_Pin;
GPIO_InitStruct.Mode = LL_GPIO_MODE_OUTPUT;
GPIO_InitStruct.Pull = LL_GPIO_PULL_UP;

// code/Echo_Pyramid_APP/Core/Src/main.c:289-291
LL_GPIO_ResetOutputPin(SPK_RST_GPIO_Port, SPK_RST_Pin);
// 100 ms 后：
LL_GPIO_SetOutputPin(SPK_RST_GPIO_Port, SPK_RST_Pin);
```

官方驱动库（`m5stack/M5Echo-Pyramid` @ `773d837cb1e30452a6e4e8b02de1ad6b97eeffd2`）：

```cpp
// src/M5EchoPyramid.cpp:23-31
_bus.begin(_wire, sda, scl);
_si5351.begin();
initI2S(bclk, lrck, dout, din, sample_rate);   // setMCLK -> delay(10)
_es7210.begin(mclk_hz, sample_rate, ES7210_INPUT_MIC1 | ES7210_INPUT_MIC3);
_es8311.begin(mclk_hz, sample_rate);
_stm32.begin();                               // resetSpeaker(); delay(100)
_pa.begin();                                  // delay(10), ID 0x5A, enable SW/boost/PA
```

STM32 I2C 协议（`protocol/M5Stack_Echo_Pyramid_I2C_Protocol_V2.pdf`）：寄存器 `0xA0` 写 `1` 复位 SPK；`0xB0` 读 USB 5V 电压（mV）；设备默认地址 `0x1A`。

### 执行

- 环境：macOS 主机；公开仓库只读 clone；PyMuPDF 提取协议 PDF 文本；Device Service 设备列表只读查询。
- 命令或动作：
  - `gh issue view 24 --repo m5stack/M5_Hardware --json ...` 确认 OPEN、无评论、作者非组织成员、正文英文。
  - 读取 Voice Pyramid 公开原理图第 1/2 页高分辨率 PNG，核对 U6/U9/STM32/AW87559/ES8311/ES7210/SI5351 供电与控制网络。
  - 读取两个官方仓库指定 commit 的源码与协议 PDF。
  - 查询本地 Device Service 设备列表，确认 `atoms3r` profile 存在但不含 Voice Pyramid 底座模型。
- 结果：完成 code-level verification；未进行实机或虚拟设备运行验证。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `NOT RUN` | 无自定义固件，本任务不涉及构建 |
| flash | `NOT RUN` | 无实机 |
| transport | `NOT RUN` | 未运行 I2C/串口；仅核对原理图与官方源码 |
| device_response | `NOT RUN` | 无实机/虚拟底座 |
| data_behavior | `NOT RUN` | 无实机/虚拟底座 |
| visual_or_physical | `NOT RUN` | 未测电源轨、复位脉冲或声学输出 |
| review | `PASS` | 原理图与官方源码交叉核对一致 |

## 验证边界

- 实机验证 `NOT RUN`：本机无 Voice Pyramid + AtomS3R 实物，无法测量 `USB_5V`、`AUDIO_VDD`、`SPK_RST` 时序，也无法复现作者固件复位。
- 虚拟设备验证 `NOT RUN`：设备列表有 `atoms3r`（simulated/display），但未建模 Voice Pyramid 底座的 ES8311、ES7210、SI5351、AW87559、STM32G030 或音频电源轨，无法执行该路径。
- 自定义固件复位根因未定位：缺少完整启动日志、ESP 复位原因、panic backtrace 与 I2C 探测轨迹；作者需提供这些信息。原理图已排除“STM32 在握手前关闭音频电源轨”的假设。
- 公开原理图页面只提供第 1、2、4 页链接；本结论只依赖第 1/2 页，未使用第 3 页内容。

## 风险与回滚

- 未执行烧录、写操作或仓库修改；无回滚事项。
- 回复保持 issue OPEN，仅发布一条英文评论。
