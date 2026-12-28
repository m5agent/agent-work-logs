# Bruce 1.0.2 在 Cardputer K132 profile 下全黑帧的归因

## 问题来源与现象

固件审查任务 `job-32c696ba2349`（`lane=SIM_PARTIAL`，`status=manual_review`，`error_code=E_NO_FRAME`）审查固件 **Bruce Pocket: Music, Notes & Files 1.0.2**，设备 Cardputer / Cardputer-Adv，版本 ID `2137342728881213441`，BIN `Bruce-CardputerADV.bin`（`4123392` bytes，SHA-256 `a9a75a85ae1e6767dacb504b3fb2f9200ddd0ce6077909dc10936f681037af18`）。归一化 8 MiB Flash（`0xff` 填充）SHA-256 为 `e4a9b8381d89aca51a96dd965a4b403cfe236942558c5fa7d7b7c0c3baa264c6`。

审查会话运行 `cardputer`（SKU K132）profile、`esp32sim` 运行时 commit `3266dad3a5a506ff530ff2752d913a9bff5560ca`（binary SHA-256 `c4517222f758498ed5740b31dc1eb6f8cb77d05b122b5cf1ecdef7a716c70e1f`）。串口显示固件完整启动并进入主菜单，输入也得到响应（`Selected: Music`）；`guest_health=PASS`、`reset_count=0`，无 panic、watchdog 或 core dump。QOM 快照中 `/board/panel/frames` 由 `339039` 增至 `340693`，`version` 由 `191939455` 增至 `192459015`，SD 侧也有命令与块读写统计，说明显示和 SD 都在工作。但审查帧始终是 `240x135`、`174` bytes 的纯黑 PNG（1 种颜色、0 个非黑像素）。

## 假设与根因

根因是 **`m5stack-cardputer`（K132）板型模型只通过 LEDC 路由置位背光，忽略 GPIO38 的普通 GPIO 输出**。该 BIN 是 Cardputer-ADV 构建，背光使用 GPIO38 的普通 GPIO 高电平；它在 K132 profile 上运行时，guest 已经完成 GPIO38 输出使能和拉高，但模型没有把该电平映射到 `lcd_bl`，于是 `SpiLcd::visible()` 为 false，`cardputer_pixels()` 返回清零的 `240x135` 缓冲区，抓帧恒为全黑。

### 代码级定位（commit `3266dad3`）

- `esp32s3/src/board/cardputer.rs`：`ledc_output_at` 只根据 `pwm(38)` 的占空比调用 `display.set_backlight(...)`；`gpio_waveform_at` 调用 `self.display.routes(cycle, &routes)` 处理 LCD 引脚，但没有读取 `routes.software_pad_output(38)`，所以 GPIO38 的普通 GPIO 输出不会改变 `lcd_bl`。
- `esp32s3/src/board/spi_lcd.rs`：`cardputer_pixels()` 在 `visible()` 为 false（要求 `!lcd_reset && lcd_bl && lcd.on && !lcd.sleeping`）时返回全零帧；`frames` 与 `pixels_written` 计数仍会递增。
- `esp32s3/src/board/cardputer_adv.rs`（`LCD_BL = 38`）：`gpio_waveform_at` 读取 `routes.software_pad_output(LCD_BL)` 并调用 `display.set_backlight(...)`，所以同一 BIN 在 ADV profile 下能显示。
- 当前 `m5/main` 的 `cardputer.rs` 仍是同样实现：只有 `ledc_output_at` 中的 `pwm(38)` 路径。

## 本地复现与证据

使用部署版 `esp32sim`（commit `3266dad3`）与同一归一化 8 MiB Flash，在原生 CLI 上运行 30 s：

```sh
"$RUNTIME/esp32sim" --chip s3 --board m5stack-cardputer \
  --rom "$S3_ROM" --boot rom --flash-image flash.bin \
  --console none --max-seconds 30 --tft-png cardputer.png
```

| 板型 | 介质 | 模型结束报告 | PNG 结果 |
| --- | --- | --- | --- |
| m5stack-cardputer | 64 MiB SD | `[cardputer] RAMWR=1221627 pixels=192073023 RDDID=0 backlight=false` | 240x135，1 色，0 非黑像素，`fdeea095…3bd923` |
| m5stack-cardputer | 无 SD | `[cardputer] RAMWR=1221611 pixels=192071909 RDDID=0 backlight=false` | 240x135，1 色，0 非黑像素，`fdeea095…3bd923` |
| m5stack-cardputer-adv | 64 MiB SD | `[emu] cardputer-adv: … 1221639 RAMWR, 192073047 pixels, MADCTL=0x60, backlight=true; …` | 240x135，40 色，5813 非黑像素（主色 `(255,165,0)` 5637），`11842fdb…c9f76d3` |

无 SD 对照仍然全黑且 `backlight=false`，排除了 #487 的 SD/SPI3 共享路由缺陷。ADV 对照使用同一固件与同一份 LCD 写入路径，仅 `backlight` 状态不同，说明 guest 的像素数据本身有效。

### MMIO trace

在 K132 profile 上加 `--debug mmio --max-seconds 3`，可观察到：

- `[wr] GPIO+0x030 (0x60004030) <- 0x00000040 pc=0x421b99c8`：`GPIO_ENABLE1_W1TS` 将 GPIO38（bit 6）设为输出；
- `[wr] GPIO+0x014 (0x60004014) <- 0x00000040 pc=0x421b9b10`：`GPIO_OUT1_W1TS` 将 GPIO38 拉高；
- 全程没有 LEDC MMIO 访问（`LEDC` 行数为 0）。

因此缺失的是模型对 GPIO38 普通 GPIO 背光电平的观察，不是 guest 未打开背光，也不是固件崩溃或镜像解析失败。

## 结论与交付

- 归因结论：模拟器板型模型缺陷；已开 [#501](https://github.com/m5agent/m5stack-esp-emulator/issues/501)。
- 未修改模拟器代码，未 push 模拟器仓库，未关闭任何 issue。
- 证据等级：`virtual-device validation`（精确固件、同一归一化 Flash、同部署版运行时，K132 带/无 SD 与 ADV 对照，含 PNG 像素统计）+ `code-level verification`（commit `3266dad3` 与 `m5/main` 的 `cardputer.rs` / `spi_lcd.rs` / `cardputer_adv.rs`）。
- 回滚方式：不适用（仅只读取证与 issue 提交）。

## 未覆盖项与风险

- 物理 Cardputer K132 / Cardputer-Adv 实机验证：`NOT RUN`。实机上 GPIO38 为背光控制脚，普通 GPIO 高电平应点亮背光，但未做硬件确认。
- 修复后板型模型复跑与审查服务重跑：`NOT RUN`。
- QEMU 后端与浏览器运行时：`NOT RUN`。
- 固件功能本身（音乐、笔记、文件管理等）未做进一步功能验证；本记录只归因首帧黑屏的模拟器侧原因。
