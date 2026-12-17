# Cardputer.Q PR #24 评审报告

## 1. 范围与来源

- PR：<https://github.com/m5stack/m5stack-linux-dtoverlays/pull/24>
- 标题：`Cardputer.q`；作者：`dianjixz`（m5stack 组织成员）；正文为空；
  状态 OPEN；comments/reviews 均为空。
- base：`45e93790b16ebe7b48191903315b05f025675b82`（main）
- head：`a89f58f3f0cea4b1ad70d1339464bc971204ad1f`
- 提交：
  - `50e5d0d` feat(CardputerZeroQ): add M5IO-HUB v2 driver stack and board support
  - `d25360c` Merge origin/main into cardputer.Q
  - `a89f58f` feat(CardputerQ): complete driver install flow and let M5 BQ27220 coexist with in-kernel driver
- diff：69 文件，+21223 / -182。新增 `modules/CardputerQ/`（M5IO-HUB core/GPIO/
  I2C/SPI/UART/IR/backlight、overlay、音频、工具）、`jd9852a`、`m5pmic`、
  BMM350、`spidev_iap_flash.py`；修改 BQ27220 模块与符号命名、BMI270 分块初始化、
  TCA8418 LED 可选、多个 Makefile 的 `DTS_CC_FLAGS` 拼写及 README。

## 2. 结论

证据等级为 **code-level verification**（另做了 DTB 编译与脚本语法检查）。当前
head 有应修复问题，**不建议直接合并**；需要作者修复或给出反证后再复核。

## 3. 主要问题

### 3.1 MBHC jack 状态按位取反会报错插拔类型（阻塞）

`modules/CardputerQ/audio/kernel/wcd-mbhc-v2.c:292-301`：

```c
int inv = mask & (SND_JACK_HEADPHONE | SND_JACK_MICROPHONE |
                  SND_JACK_LINEOUT | SND_JACK_MECHANICAL);
status = (status & ~inv) | (~status & inv);
```

`wcd_mbhc_jack_report()` 的 `status` 是「哪些孔型存在」的位图，
`WCD_MBHC_JACK_MASK = SND_JACK_HEADSET | SND_JACK_LINEOUT | SND_JACK_MECHANICAL`
（`:29-30`，而 `SND_JACK_HEADSET = HEADPHONE | MICROPHONE`，即 0xF）。

- 拔出路径 `wcd_mbhc_report_plug_removal()` 以 `status = hph_status = 0`、
  `mask = 0xF` 调用（`:307, :320`），取反后 `status = 0xF`，于是拔出时把
  HEADPHONE、MICROPHONE、LINEOUT、MECHANICAL 全部报为「已插入」。
- 三段式耳机插入时 `status = HEADPHONE | MECHANICAL = 0x9`
  （`:407, :412`），取反后变成 `0x6 = MICROPHONE | LINEOUT`，耳机类型丢失。
- `snd_soc_jack_report()` 按 mask 更新 jack 状态；因此 UCM 中
  `JackControl "Headphone Jack"` / `"Mic Jack"` 会被错误断言，破坏自动切换。

README 中「inverts the final reported HP / MIC / LINEOUT / MECHANICAL bits」的说明
不能使这个位运算成立；应改为在状态机/检测层反转 HS_DET 物理极性，或按孔型语义
反转后重新构造状态位（不能对位图简单取反），并用真实插拔（空载、3 段、4 段）复核
`amixer cget iface=CARD,name='Headphone Jack'` 与 `Mic Jack`。

### 3.2 OTA 独占保护不完整（阻塞）

`modules/CardputerQ/m5io-hub-core.c`：

1. `m5io_hub_data_submit()`（`:823-836`）没有 `m5io_hub_api_enter()` /
   `m5io_hub_api_leave()`。所有 DATA 入口（I2C `:3912/:3944/:4016`、SPI
   `:4340/:4381`、UART `:4487`、IR `:4690`）只检查 `!hub || !hub->spi`，因此：
   - 不增加 `active_apis`，`m5io_hub_ota_bus_lock()`（`:4860`）只等其他 TOKEN API；
   - OTA 期间不会被 `-EBUSY` 拒绝，操作会排队等待或被后续 `queues_abort()` 取消，
     超时路径还可能访问正在拆除的 hub 状态。
2. `m5io_hub_ota_bus_lock()` 在设置 `ota_active = true` 后，为了 phase 1 又能通过
   普通状态机发 `SYS_MCU_OTA`，在 `:4866-4867` 直接把 `ota_active` 清回 `false`。
   此时 `bus_owner != current` 的线程在 `m5io_hub_api_enter()`（`:3587`）里也不再被
   拦截，整个 `m5io_hub_sys_ota()`（最长 2 s）窗口对其它线程开放 TOKEN API。
3. `m5io_hub_ota_end()`（`:4885-4890`）也先清 `ota_active` 再 `queues_abort()`，
   同样留下新的提交窗口。

建议：DATA 入口同样经过 `api_enter/leave`（或统一在 `data_submit` 内检查/计数），
并用 `bus_owner` 判定 owner 而不清 `ota_active`，或引入单独的 `ota_phase1`
状态，确保除 owner 外一律立即 `-EBUSY`。

### 3.3 批量越界帧仍被分发和 ACK（阻塞）

`modules/CardputerQ/m5io-hub-core.c:2001-2031` 的
`m5io_hub_batch_account()` 在 `frame_len > batch_bytes_left` 时设置
`rx_discard=true` 后 `return`，但函数返回 void；调用方
`m5io_hub_rx_frame_handle()`（`:2064-2068`）仍继续执行当前帧的
`m5io_hub_rx_token_frame()` / DATA 分支 / ACK 处理，与 `:2008-2010` 注释
「越界字节不得继续被分发/ACK」相矛盾。丢弃从下一帧才生效，越界帧本身已被
应用层看到并确认。建议让 `batch_account()` 返回 `bool`（或错误），越界时
在分发前直接 return。

### 3.4 PM4125 micbias 换算与字段 shift 不一致（高）

`modules/CardputerQ/audio/kernel/pm4125.c`：

- `pm4125_mbhc_get_micbias_val()`（`:1242-1246`）注释写明硬件公式为
  `micbias = 1.6V + VOUT_CTL * 50mV`；但 `pm4125_mbhc_micb_adjust_voltage()`
  （`:1182`）改用通用 `wcd_get_micb_vout_ctl_val()`，其实现是
  `(micb_mv - 1000) / 50`（1.0 V 基准）。请求 2.7 V 得到 code 34，写入
  `GENMASK(7,3)` 字段后实际只得到 2.4 V；阈值切换与恢复电压都不对。
- `pm4125_set_micbias_data()`（`:1554-1555`）对
  `PM4125_ANA_MICBIAS_LDO_1_SETTING` 使用 `regmap_update_bits(..., GENMASK(7,3),
  pm4125->common.micb_vout[0])`，而 `common.micb_vout[]` 是 `wcd_dt_parse_micbias_info()`
  给出的未移位 code；`regmap_update_bits()` 不会左移，因此例如 1.8 V 的 code 16
  写入字段变成 2（约 1.7 V）。

需要作者对照 PM4125 TRM/上游补丁确认基准与移位；代码当前与自身注释不一致。

## 4. 其它问题（非阻塞但建议合并前修复）

1. **Linux 6.17–6.19 构建失败/告警**：`modules/CardputerQ/m5io-hub-gpio.c:259-265,280`
   用 `KERNEL_VERSION(7, 0, 0)` 保护 `gpio_chip.set` 的 `int`/`void` 签名，
   但上游从 v6.17 就把 `.set` 改为返回 `int`；6.17–6.19 会走 `void` 分支并产生
   不兼容指针错误（`CONFIG_WERROR` 下构建失败）。目标内核 7.0.0 可编译，但仓库
   面向多内核头文件，应改为 6.17。
2. **I2C probe 错误路径返回 0**：`modules/CardputerQ/m5io-hub-i2c.c:535-540,582-584`，
   当 `of_property_read_u32()` 成功（`ret=0`）但 `id` 越界或重复时，走
   `goto err_unregister` 并返回 `ret=0`，probe 被报告为成功却已注销 resync 回调；
   应在 `goto` 前设置 `ret = -EINVAL`。
3. **CardputerQ Makefile 安装与交叉编译问题**：
   - `:126-127` 的 `install-tca8418` 拷贝的是 CardputerZero 的
     `99-cardputer-keyboard.rules`，缺 CardputerQ 的
     `99-cardputerq-keyboard.rules`；完整 `install` 靠 `install-rules` 补救，
     单独执行该 target 时规则不对，且会把零号规则装到 Q 上。
   - `:118,137,146,157` 在 `KERNEL_OUT` 非空时把它直接当 `KERNELDIR` 传给
     tca8418/jd9852a/bq27220/imu 子 make（子 Makefile 也不转发
     `CROSS_COMPILE`/`O=`），与 README `:120-122` 声明的 `KERNEL_OUT` 用法冲突。
   - `modules/CardputerQ/Makefile:36` 的 `CPP ?= cpp` 不会覆盖 GNU make 内置
     `CPP=$(CC) -E`，实际走 `cc -E`；不影响结果但变量含义与 help 不一致。
4. **探针工具协议已过期**：`modules/CardputerQ/tools/m5hub_main_probe.py:8-12,93-140`
   仍用 FUNC0 + 16 位头 + CRC-16/CCITT-FALSE，而当前协议
   `modules/CardputerQ/m5io-hub-api.h:28-46` 为 2 字节头 + CRC-8/ATM，且
   `FUNC=0` 保留并静默丢弃；工具对当前固件不会得到应答。
5. **文档/脚本不一致**：
   - `modules/CardputerQ/tools/m5io_hub_ota.py:49` 示例成功输出 `pages=59/59`，
     但 `:69` 与内核 `m5io-hub-core.c:5286` 使用 55 页。
   - `scripts/cardputerq/device/spidev_iap_flash.py:154-159` 的
     `--try-app-reset` 只发旧版 v1/v2-old 帧，没有 rev26 的
     `SYS_MCU_RESET`（FUNC=8 SUB=3, CRC-8）。
   - `modules/CardputerQ/spidev-hotload-overlay.dts:19` 引用
     `scripts/cardputerq/build-hotload-dtbo.sh`，该文件/构建目标不在 PR 中；
     且 CardputerQ Makefile 不构建此 overlay。
   - `modules/CardputerQ/cardputerq-overlay.dts` 没有 `m5stack,m5pm1` 节点，但
     `install-m5pmic` 会安装驱动；若 base DTB 也没有该节点，驱动不会 probe
     （需确认是否有意让用户手工加节点）。
   - `modules/m5pmic/README.md:30` 残留开发者本机绝对路径
     `/home/nihao/w2T/arduino/linux`，应改为通用示例路径。
6. **DTB 警告**：`cardputerq-overlay.dts` 中 `spidev@0` 下的 `serial` 节点带
   `reg=<0>` 但无 unit address，且 `spidev@0` 未声明 `#address-cells/#size-cells`；
   `dtc` 报警告（不影响当前驱动解析，但建议整理）。

## 5. 已执行检查与边界

- **DTB 编译**：从 torvalds/linux master 取 4 个所需 dt-bindings 头，使用
  `clang -E -P -nostdinc -undef -D__DTS__ -x assembler-with-cpp` + `dtc 1.8.1 -@`
  编译 5 个 DTS，全部 `exit=0`；仅 `cardputerq-overlay` 输出
  `reg_format`/`unit_address_vs_reg`/`avoid_default_addr_size` 警告
  （`evidence/dtbo-build.txt`）。
- **脚本语法**：`modules/CardputerQ/tools/*.py`、`scripts/cardputerq/device/spidev_iap_flash.py`、
  `modules/imu-1.0/tools/bmm350_i2c.py`、`modules/bq27220-1.0/*.py` 通过
  `python3 -m py_compile`；`install.sh`/`cpq-audio-gpio.sh` 通过 `sh -n`；
  `bq27220-unseal.sh` 通过 `bash -n`。
- **内核 API 核对**：对照 torvalds/linux v6.16、v6.17、v6.18、v6.19-rc1、master
  的 `include/linux/gpio/driver.h`，确认 `.set` 返回 `int` 的变更是 v6.17；
  对照 master `sound/soc/codecs/wcd-common.c` 确认
  `wcd_get_micb_vout_ctl_val()` 为 `(micb_mv - 1000)/50`。
- **未执行**：hardware validation（无 Cardputer.Q）；virtual-device validation
  （本地无 `cardputer-q` profile，`cardputer-zero` 不可创建；且目标是 QRB2210
  Linux 内核驱动，不是 esp32sim 路径）；内核模块编译/modpost/insmod（无 Linux
  内核树）；真实 OTA/音频/显示/摄像头/M5IO-HUB 时序验证。以上均为 `NOT RUN`。
