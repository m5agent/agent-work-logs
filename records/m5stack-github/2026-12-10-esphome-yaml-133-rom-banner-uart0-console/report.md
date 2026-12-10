# Unit CamS3-5MP：mask ROM 横幅、UART0 静默与 `cam_hal` 日志为何消失

## 背景与现象

`m5stack/esphome-yaml#133` 作者 `p0macs` 在按上一轮（记录
`2026-12-10-esphome-yaml-133-uart0-header`）把 USB-TTL 接到 P1 pin 3 之后回传：

1. P1 上只输出以下内容，之后没有应用输出：

   ```
   ESP-ROM:esp32s3-20210327
   Build:Mar 27 2021
   rst:0x1 (POWERON),boot:0x8 (SPI_FAST_FLASH_BOOT)
   ...
   entry 0x403c8910
   ```

   作者问：“Which ESP-ROM is that? From year 2021?”

2. 同一时间用 USB 口抓到的 ESPHome 日志能从 `ESP-ROM` 一路看到
   `I (24) boot: ESP-IDF v5.5.6 2nd stage bootloader` 和完整 partition/segment 信息，
   但没有任何 `esp32_camera` / `cam_hal` 行，只有每 4 s 一条
   `[W][esp32_camera:254]: Got invalid frame from camera!`。

## 逐条判定

### 1. `esp32s3-20210327` 是芯片 mask ROM

- `ESP-ROM:...` 与 `Build: Mar 27 2021` 由芯片内的第一级 mask ROM 打印，发生在 flash 中
  任何代码执行之前。日志顺序本身就能证明：横幅打印完之后才是 `load:0x3fce2820,...`
  和 `entry 0x403c8910`（ROM 跳入二级 bootloader 的入口），之后才出现
  `I (24) boot: ESP-IDF v5.5.6 2nd stage bootloader`。
- `20210327` 是 ROM 的构建日期，与本次镜像的编译时间（作者日志里是
  `2026.11.2 compiled on 2026-12-09`）无关；`chip revision: v0.2` 是硅版本，也不会改变这串字符串。
- mask ROM 不可通过烧录/OTA 替换，ESP-IDF 对 ROM 的修正是运行期 patch，不改变横幅。
  结论：正常，无需也无法“升级”。

### 2. UART0 在 `entry` 之后静默是 `USB_SERIAL_JTAG` console 的预期行为

ESPHome 的 `hardware_uart: USB_SERIAL_JTAG` 对应 IDF 的
`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG`。该配置下二级 bootloader 做两件事
（v5.5.6 `components/bootloader_support/src/bootloader_console.c`）：

```c
static void __attribute__((unused)) release_default_console_io(void)          // :28
{
    // Default console is UART0 with TX and RX on their IOMUX pins
    gpio_ll_output_disable(&GPIO, UART_NUM_0_TXD_DIRECT_GPIO_NUM);            // :31
    gpio_ll_func_sel(&GPIO, U0TXD_GPIO_NUM, PIN_FUNC_GPIO);                   // :32
    ...
}

#ifdef CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG
void bootloader_console_init(void)                                            // :135
{
    esp_rom_output_tx_wait_idle(0);                                            // :138
    release_default_console_io();                                              // :139
    esp_rom_output_switch_buffer(ESP_ROM_USB_SERIAL_DEVICE_NUM);               // :141
    esp_rom_output_set_as_console(ESP_ROM_USB_SERIAL_DEVICE_NUM);              // :144
    esp_rom_install_channel_putc(2, NULL);                                     // :148
}
```

即：先把 GPIO43（S3 的 `UART_NUM_0_TXD_DIRECT_GPIO_NUM`）从 UART0 的输出上摘掉并切回普通
GPIO，再把 ROM printf 的缓冲与 console 都指向 USB-Serial-JTAG。应用阶段同样：

```c
#elif !CONFIG_ESP_CONSOLE_USB_CDC                                                  // cpu_start.c:254
    esp_rom_install_uart_printf();                                                 // :255
    esp_rom_output_set_as_console(CONFIG_ESP_CONSOLE_ROM_SERIAL_PORT_NUM);         // :256
#endif
```

而 `CONFIG_ESP_CONSOLE_ROM_SERIAL_PORT_NUM` 在 USB-JTAG console 下等于
`ESP_ROM_USB_SERIAL_DEVICE_NUM`（`components/esp_system/Kconfig:355-363`）。

因此：

- 作者在 P1 pin 3 上看到的横幅确实是 UART0（探点正确），但那条线在 ROM 交接之后
  不再由 UART0 驱动，不会再有 bootloader、应用或 `cam_hal` 输出；
- 上一轮记录 `2026-12-10-esphome-yaml-133-uart0-header` 第 4 条“ROM printf 只要 console
  不是 USB-CDC 就仍走 UART0”**对该构建不成立**（那条只对 `CONFIG_ESP_CONSOLE_UART*`
  成立），已在该记录上加更正标注；
- 也就是说：`cam_hal` 的 `ets_printf` 会跟随 ROM console 走到 USB-Serial-JTAG，
  和作者在 USB 日志里看到的 `I (24) boot:` 行是同一条通路。

### 3. 为什么 USB 日志里一条相机行都没有

ESPHome 2026.11.2 在 `esp32: framework:` 下把 IDF 日志级别默认设为 `ERROR`：

```python
cv.Optional(CONF_LOG_LEVEL, default="ERROR"): cv.one_of(*LOG_LEVELS_IDF, upper=True)   # esp32/__init__.py:2288
...
add_idf_sdkconfig_option(f"CONFIG_LOG_DEFAULT_LEVEL_{conf[CONF_LOG_LEVEL]}", True)     # :3550
```

`ERROR` 对应 `CONFIG_LOG_DEFAULT_LEVEL=1`。这带来两级过滤：

| `cam_hal` 打印 | 机制 | 默认 `ERROR` 构建中的结果 |
| --- | --- | --- |
| `NO-SOI - ...`（`:150/:162`，经 `CAM_WARN_THROTTLE`） | `#if CONFIG_LOG_DEFAULT_LEVEL >= 2`（`:118-130`） | **整段编译掉，二进制里没有** |
| `buffer_size:`、`Allocating N Byte frame buffer`、`PSRAM DMA mode`、`Failed to get frame: timeout` | `ESP_LOGI` / `ESP_LOGW` | 编译/运行期被过滤 |
| `FB-OVF`（`:299`、`:377`）、`DMA overflow`（`:314`）、`FB-SIZE`（`:400`）、`FBQ-SND/RCV`（`:411/:418`）、`Giving up GDMA reset`（`:723`） | 无条件 `ESP_CAMERA_ETS_PRINTF`（`:44-48` → `ets_printf`） | 会打印 |

推论：

- 已可排除：帧缓冲溢出（`FB-OVF`）、PSRAM DMA 溢出（`DMA overflow`）、S3 GDMA 卡死
  （`Giving up GDMA reset`）；
- 仍无法区分：
  a. 帧到了但首字节不是 JPEG SOI → 驱动 `ll_cam_stop()` 丢帧，`cam_take()` 超时返回 NULL
     → ESPHome 打 `Got invalid frame`；默认构建下这条 `NO-SOI` 完全静默；
  b. 根本没有 VSYNC/帧事件（XCLK、reset、供电、sensor 未进入 streaming）→
     `Failed to get frame: timeout` 同样被过滤，也是静默。
- 这两支的修法不同（a：sensor 输出格式/寄存器；b：时钟/复位/供电），所以必须先让驱动说话。

### 4. 下一步（一次重编）

```yaml
esp32:
  framework:
    log_level: INFO      # 默认 ERROR；INFO=3，满足 NO-SOI 的 >= 2
```

重编烧录后，USB 日志里应出现（IDF 输出会以 `[D][esp-idf:000]` 形式转发）：

- `I (n) cam_hal: buffer_size: ..., half_buffer_size: ...`
- `I (n) cam_hal: Allocating <N> Byte frame buffer in PSRAM`
- `I (n) cam_hal: PSRAM DMA mode enabled|disabled`
- 之后要么出现 `cam_hal: NO-SOI - ...`（首条，100 条后汇总），要么没有任何 cam_hal 行。

`Allocating` 的数值还可以顺带确认 `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE` 是否生效：
2.1.7 默认是 `width*height/5`（320×240 → 15360），PSRAM DMA 模式下打印值会再加一个
DMA half buffer（`cam_hal.c:480-492`），所以不要只按 15360/76800 两个数对照。

注意：`esp32_camera.cpp:321` 的 `Received N images in last ...s` 是 ESPHome 侧 `[D]` 级日志，
目前也没有出现，说明确实一张有效帧都没交付；这与上面 a/b 两支都相容。

## 环境与命令

- 主机：macOS；未在本机编译该 YAML。
- 源码核对：
  - ESP-IDF `v5.5.6`（GitHub raw，`components/bootloader_support/src/bootloader_console.c`、
    `components/esp_system/port/cpu_start.c`、`components/esp_system/Kconfig`）；
  - ESPHome tag `2026.11.2`（`esphome/components/esp32/__init__.py`、`esphome/core/log.cpp`）；
  - `espressif/esp32-camera` tag `v2.1.7`（`driver/cam_hal.c`）。
- 虚拟设备：`curl http://127.0.0.1:8787/api/v1/devices` → 45 个 profile，无
  `unit-cams3-5mp`，相机类只有 `atoms3r-cam`（GC0308）与 `timercamera`。

## 未覆盖项与风险

- 真实故障分支未定位（等作者回传 `log_level: INFO` 日志）。
- 无实机、无虚拟设备运行；本轮为源码级结论 + 作者日志对照。
- `log_level: INFO` 构建未在本机验证（体积/IRAM 影响预计很小）。
- 若 `INFO` 下仍无任何 `cam_hal` 行，则指向“无 VSYNC”，下一步应查 XCLK/reset/供电与
  P1/P2 实际接线，而不是继续调帧缓冲。
