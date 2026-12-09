# UART0 引脚定位证据

## 原理图

- 文件：`SCH_UNIT_CAMS3_V1.0.pdf`（Unit CamS3-5MP，SKU U174-B）
- 地址：<https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/1050/SCH_UNIT_CAMS3_V1.0.pdf>
- SHA-256：`78e6a140622e1f84c5e716fbcd4b27fdb78e03ded97a137eb4ef3a4e7277c06b`
- 页：1/1，网格 C3-C4（P1/P2 排针）、C4-D4（J1）

裁切图：`sch-uart0-header.png`（10× 放大，SHA-256
`ae7b0588ed95f52dfbc35b7f5983aee32e5e3d7d36016536559f976d7b8e99c7`）

| 连接器 | pin 1 | pin 2 | pin 3 | pin 4 |
| --- | --- | --- | --- | --- |
| P1 `Header 4` | GPIO3 | **RXD0 (GPIO44)** | **TXD0 (GPIO43)** | +5V |
| P2 `Header 4` | GPIO8 | EN | GPIO0 | GND |
| J1 `HY-2.0_UART` | RX/D- = GPIO19 | TX/D+ = GPIO20 | VCC(+5V) | GND |

模组侧：`U5 ESP32-S3-WROOM-1-N16R8`，pin 36 = `RXD0`，pin 37 = `TXD0`；
GPIO43 = U0TXD、GPIO44 = U0RXD（ESP32-S3 数据手册 Table 2-4）。

## 驱动打印路径

`espressif/esp32-camera` v2.1.7 `driver/cam_hal.c`：

```
44  #if CONFIG_LOG_DEFAULT_LEVEL_NONE
45  #define ESP_CAMERA_ETS_PRINTF(f, ...)
46  #else
47  #define ESP_CAMERA_ETS_PRINTF(f, ...) ets_printf(f, ##__VA_ARGS__)
48  #endif
...
299   ESP_CAMERA_ETS_PRINTF(DRAM_STR("cam_hal: FB-OVF\r\n"));      // !psram_mode
314   ESP_CAMERA_ETS_PRINTF(DRAM_STR("cam_hal: DMA overflow\r\n")); // psram_mode
340   "NO-SOI - JPEG start marker not at pos 0 (PSRAM)"
501   ESP_LOGI(TAG, "Allocating %d Byte frame buffer in %s", ...)
581   ESP_LOGI(TAG, "PSRAM DMA mode %s", ...)
```

`ets_printf` 到 UART0 的安装点，ESP-IDF v5.5.1
`components/esp_system/port/cpu_start.c`：

```
228  #if CONFIG_ESP_CONSOLE_NONE
229      esp_rom_install_channel_putc(1, NULL);
230      esp_rom_install_channel_putc(2, NULL);
231  #elif !CONFIG_ESP_CONSOLE_USB_CDC
232      esp_rom_install_uart_printf();
233      esp_rom_output_set_as_console(CONFIG_ESP_CONSOLE_ROM_SERIAL_PORT_NUM);
```

（`CONFIG_ESP_CONSOLE_USB_SERIAL_JTAG=y` 落入 231-233 分支，ROM printf 仍走 UART0。）

## 未取到的证据

- 无实机，P1/P2 是否已焊针、外壳 G43/G44 丝印对应关系未用实物确认。
- Device Service 无 `unit-cams3-5mp` profile，无法虚拟复现。
