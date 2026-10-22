# Cardputer ADV 公开 Bruce 固件运行验证报告

## 背景

公开热门固件下载和静态分析已经通过。Cardputer Bruce 描述明确包含
WiFi、BLE、RFID、RF 等能力，因此需要在 Device Service 中尝试实际启动。

固件 metadata 支持 original Cardputer 与 Cardputer ADV。当前 M5Stack
模拟设备只有 `cardputer-adv`，本轮在该 profile 上运行。

## 执行

```text
device_id=cardputer-adv
runtime=qemu
firmware=Bruce for Cardputer & ADV 1.16
```

- Device Service firmware：
  `30f8ada7a0234978dbe515d6d83c0abd56fcd51e9b209beb00cbec6c8e462f4b`
- session：`87241d581c1e4498b9ec40fdd9b6d8d4`

## 结果

串口进入 S3 ROM、bootloader 和 app：

```text
SMART ROM esp32s3
SPI_FAST_FLASH_BOOT
entry
esp_core_dump_flash: Incorrect size
esp_littlefs: corrupted dir pair
esp_littlefs: mount failed
```

随后仍能驱动 framebuffer，画面显示：

```text
LittleFS is Full
```

截图：`evidence/cardputer-adv-bruce.png`

尺寸：240x135；SHA256：
`ae4ba015f6304a765c47efe543a43fd235740b410b6ec2cc63ad8ef085533fa5`

## 判断

- bootloader / app / display：`PASS`
- LittleFS / application readiness：`PARTIAL`
- WiFi/BLE menus and data path：`NOT RUN`
- real hardware：`NOT RUN`

该项目前被 LittleFS image/format semantics 阻塞，不能从画面推断网络功能。

## 风险与回滚

- session 已 stop，`purge=0`；
- 没有真机烧录或不可逆操作；
- 临时固件不进入源码或记录仓库；
- 无源码回滚项；后续需要单独修复 LittleFS 初始化/Flash 写路径。
