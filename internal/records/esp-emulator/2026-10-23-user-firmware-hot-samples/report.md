# 热门用户固件模拟器回归与修复报告

## 1. 目标

对每个可运行 M5Burner ESP 固件的模拟设备选取最多 3 个高下载量用户固件，
通过 Device Service 完成镜像上传、虚拟烧录、启动、串口观察和主输入注入。
已发布固件优先假定自身功能正常，把失败归因到模拟器或板级模型，并通过最小
修复与回归验证根因。

验收层级：

- `flash`：Device Service 接受 merged image，并生成 8/16 MiB 虚拟 flash。
- `transport`：串口真实输出，I2C/SPI/GDMA 等控制器产生设备级收发。
- `device_response`：板级器件、固件任务和 BootROM 有协议级响应。
- `data_behavior`：输入、帧、QOM 或设备寄存器随固件行为变化。
- `visual_or_physical`：仅限模拟 framebuffer，不等同真实屏幕或硬件。
- 真机：本次 `NOT RUN`。

## 2. 样本覆盖

M5Burner 排序使用 `MOST_DOWNLOADED`。候选必须与设备芯片、flash 大小和镜像
格式兼容；在存在足够兼容替代样本时排除基线 UIFlow2。

| 设备 | 样本数 | PASS | PARTIAL | FAIL |
| --- | ---: | ---: | ---: | ---: |
| AtomS3R | 3 | 2 | 1 | 0 |
| Cardputer ADV | 3 | 3 | 0 | 0 |
| Core2 | 3 | 0 | 1 | 2 |
| CoreS3 | 3 | 3 | 0 | 0 |
| NanoC6 | 3 | 0 | 2 | 1 |
| Nesso N1 | 3 | 0 | 3 | 0 |
| PaperColor | 3 | 3 | 0 | 0 |
| PaperMono | 3 | 3 | 0 | 0 |
| StackChan | 3 | 3 | 0 | 0 |
| StamPLC | 2 | 1 | 1 | 0 |
| StickS3 | 3 | 3 | 0 | 0 |
| StopWatch | 3 | 3 | 0 | 0 |
| Tab5 | 3 | 0 | 2 | 1 |
| 合计 | 38 | 24 | 10 | 4 |

CardputerZero 是 ARM64 Linux 设备。实际查询 M5Burner 后，
CardputerZero ESP 固件数量为 0，因此不在 38 个 ESP 样本内。

## 3. 根因与修复

### 3.1 固件选择和下载

- 新 CDN 的 `404` 会回退到公开 legacy firmware URL。
- ESP32-P4 bootloader 位于 `0x2000`，静态分析现在按 P4 memory map 识别。
- 通用矩阵工具记录下载量、rank、SHA256、静态分区/镜像分析和 session。

### 3.2 Device Service

- Core2 和 Tab5 默认使用 exact host-image，避免 Core2 ROM 下载握手偶发失败
  与 `esp-emu 0.50.0` Tab5 esptool 不支持高地址 flash 区的问题。
- Core2 service session 暴露 QEMU 支持的 4 MiB PSRAM 模型。
- Tab5 启动时默认接入 `0x32/0x41/0x43/0x44/0x68` 板载 I2C 寄存器器件。
- NanoC6 按键映射到 `/machine button-gpio9`。

### 3.3 ESP32-S3

热门样本暴露并修复了：

- S3 APPCPU reset 与 mailbox 启动：软件 reset strobe 不再读回为有效电平，
  APPCPU reset 不再触发整机 reset，并增加 `0xff` CPU-id sentinel alias。
- S3 cache：`EXTMEM_*CACHE_CTRL1` 保存完整寄存器值，避免 PSRAM 配置位丢失。
- Xtensa reset：恢复 `CPENABLE=0xff`，消除 CrossPoint 的 coprocessor
  exception。
- S3 LEDC：实现 S3 timer `0xa0+` 与 CONF `0xd0` layout，消除 Cardputer
  Meshtastic 的 `IntegerDivideByZero`。
- CO5300：每个四字节 QSPI opcode 明确结束上一笔像素事务，StopWatch 小智
  恢复配网 UI。
- SPI panel：D/C 不稳定时依据 DCS command 和像素长度推断 command/data
  phase；修复直接 MISO/DMA RX。
- StamPLC：接入第二个 PI4IOE，并为 `ina226/lm75/aw9523/pi4ioe` 使用唯一
  QOM 名称。
- AtomS3R：补齐 ES8311/PI4IOE 地址和 SPI panel command inference。

### 3.4 ESP32-C6

- I2C 只有 8 个 command register；`0x80` SCL reset 不再被当成命令寄存器，
  空 RX FIFO 返回 `0xff`，DONE 后清除低命令字段。
- 增加 PCR LEDC clock 与 compact LEDC register layout。
- 修正 SPI2 user/misc/din/dout、W0 window、DMA_CONF 和 `TRANS_DONE` IRQ。
- OUT descriptor 驱动 SPI MOSI，SPI MISO 写回 IN descriptor。
- 共享 GDMA 增加 OUT FIFO empty 与 descriptor completion 握手。

这些修改让 Nesso Meshtastic 从 I2C 卡死、LEDC assert 推进到实际产生部分
像素；但应用仍出现 FreeRTOS/flash 生命周期问题，因此只记为 `PARTIAL`。

### 3.5 Tab5 修复验证

修复前 I2C scan 仅看到 `0x50`，固件在 PI4IOE 写寄存器时得到
`ESP_ERR_INVALID_STATE` 并 abort。接入板载 I2C 后 scan 看到
`0x32/0x41/0x43/0x44/0x50/0x68`，初始化继续执行到 MIPI DSI panel。

这证明服务启动参数遗漏是确定根因之一，但 Tab5 仍缺上传固件匹配 ELF、
动态 P4 I2C、MIPI DSI、I2S/CSI/SDIO 等闭环，不能升级为 `PASS`。

## 4. 执行与证据

主要运行：

```bash
python3 platform/tools/user_firmware_matrix.py \
  --service-url "$M5_DEVICE_SERVICE_URL" \
  --devices <device-list> --per-device 3 \
  --out-dir "$USER_FIRMWARE_OUT"

PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --out-dir <matrix-output>

PYTHONPATH=platform/tools python3 -m unittest discover \
  -s platform/tests -p 'test_*.py'
```

结果：

- 用户固件：38 样本，24 `PASS`、10 `PARTIAL`、4 `FAIL`。
- 平台测试：156/156 `PASS`。
- `runtime_coverage`：`PASS`。
- `peripheral_catalog`：`PASS`。
- 67-case 外设矩阵：65 `PASS`、2 `FAIL`。
- `core2-audio` 单跑：`PASS`。
- `core2-power-monitor` 单跑：`PASS`。

完整结果见 `evidence/user-firmware-matrix.summary.json`、
`evidence/peripheral-matrix-67.summary.json` 和
`evidence/validation.summary.json`。

## 5. 失败与剩余边界

### FAIL

- Core2 UIFlow：banner 后出现 Core2 interrupt/cache WDT；单跑外设 case
  可通过，但用户镜像仍不稳定。
- Core2 AWS：ATECC608 calibration/init 返回 `0xf0`，固件主动 abort。
  这是一个明确的板级安全元素模型缺口。
- NanoC6 Zigbee：`Zigbee_main` Task WDT，寄存器指向
  `0x600ad000/0x600af804` 路径；C6 QEMU 尚无 IEEE 802.15.4
  controller/radio data plane。
- Tab5 UserDemo：启动后 main Task WDT，未产生可用 framebuffer。

### PARTIAL

- AtomS3R OpenAI：有启动输出但未形成完整应用证据。
- Core2 FactoryTest：进入 I2C/板级扫描，无可用截图。
- NanoC6 Factory/Evil：串口级启动有限，无应用 UI。
- Nesso Launcher/Meshtastic/Bruce：部分 UI 或串口后出现 FreeRTOS、
  二次 BootROM chip-id 或 SD/flash 生命周期问题。
- StamPLC UserDemo：FAT/配置写入和 IO expander 初始化失败，黑屏。
- Tab5 Launcher/小智：到达 bootloader 或 MIPI DSI 初始化，但缺完整应用帧。

## 6. 影响和回滚

- 主仓库 patch 的 base 为 `48960468a297a47f66584a363f21df1b7a20d0cc`，
  对应最终提交 `5508a34`、`892278d`、`8297d0e`；已在 clean worktree
  执行 `git apply --check` 和 `git diff --check`。
- S3/C6 patch 是现有 QEMU patch 栈上的增量补丁，均通过 clean baseline
  应用检查、当前工作树反向应用检查和 `git diff --check`。
- Tab5 I2C、Core2 PSRAM 与 exact host-image 是 Device Service 行为变更；
  回滚方式是撤销 `platform/tools/device_service.py` 中对应默认值，并移除
  S3/C6 增量 patch。
- 所有修改均可在单一设备或单一后端回退，没有迁移持久数据。

## 7. 未覆盖验证

真实硬件烧录、屏幕、触摸、音频、射频、SD 文件和长时间稳定性全部
`NOT RUN`。本记录中的可执行结论均标记为虚拟设备验证；不能描述为物理硬件
测量，也不能据此推断未建模的射频、电气或机械行为。
