# 热门公开固件 Device Service 运行矩阵报告

## 背景

公开下载和静态分析已经 6/6 PASS，但静态有效不等于应用可启动。用户要求
继续使用公开固件验证模拟器；本报告通过 Device Service `/api/v1` 启动五个
候选，保留 serial、frame、QOM 和 session 历史。

## Core2 Bruce 1.16

- firmware ID：`1897200000000000013`
- CDN SHA256：
  `734edd3e46ca93f92750598c3ac24d1a4a8d59f5548df6bce228afe5ed007383`
- Device Service firmware：
  `f2c14a7fdf0c685731d8d491e3cf82f675b967f86e65eeb2277e88516ce22601`
- session：`22b3fccba1e643d9b8b1f6ba2c2c956b`

结果：

- bootloader/ROM 启动；
- 进入 Arduino/Bruce app；
- 读取 app 配置并初始化 SD/theme；
- 320x240 frame 显示 `Bruce 1.16` 与 `PREDATORY FIRMWARE`。

这是 app/UI PASS。启动日志同时出现 SD 未挂载和 theme 文件缺失，属于应用
可选资源缺失，不阻止 UI。

![Core2 Bruce](evidence/core2-bruce.png)

## CoreS3 SecuriSuite 1.0.0

- firmware ID：`1897200000000002071`
- CDN SHA256：
  `70ff64d57e1a18b0b65b00dcc9ad98e1ca6c2174fe1a83db4839a99d3931a956`
- session：`d4c583d67eaa4646b45e5cfc44867684`

结果：

- ESP32-S3 ROM/bootloader 启动；
- M5GFX 自动识别 `board_M5StackCoreS3`；
- PartitionManager 发现 6 个 app slot；
- 320x240 frame 显示 `Firmware Launcher`，包含载入固件、分区管理、工具、
  备份等菜单。

这是 app/UI PASS。

![CoreS3 SecuriSuite](evidence/cores3-securisuite.png)

## StickS3 Bruce 1.15

- firmware ID：`1897200000000002734`
- CDN SHA256：
  `410b79846d089b58756f0e6a4f2379ade6c5d1d6c95eb0f47ba6a23997219ffa`
- session：`a3a9b6abf04d41e394f109a3e7ccf6e9`

结果：

- ROM/bootloader 正常；
- 进入 app；
- 观察到 `not found otadata`；
- LittleFS mount/format 失败；
- SD mount 失败；
- capture 为 135x240 黑帧。

状态：`PARTIAL`。启动链越过 QIO，但镜像分区/VFS 初始化未闭环。

## NanoC6 Evil-NanoC6 v1.0

- firmware ID：`1897200000000000021`
- CDN SHA256：
  `97dcb58378b67164eb397bd0904988932fa2210260a1ec67878e2e397f5b8618`
- session：`6b9c34076f8c412d9247b17b6d7faabb`

结果：

```text
qio_mode: Failed to set QIE bit, not enabling QIO mode
assert failed: __esp_system_init_fn_init_flash startup_funcs.c:95
Rebooting...
```

串口在约 12 秒内持续循环，最终 serial 超过 600 KiB，未进入 app。

状态：`FAIL`，失败在 ESP-IDF flash init。

## Arduino Nesso N1 Nesso_base 1.1.0

- firmware ID：`1897200000000001056`
- CDN SHA256：
  `5aa95f8bf4bc84ece2667c28cfdc4c2c2306628cf90846226946c0cc10a3da24`
- Device Service firmware：
  `52c5d44a7fa7da6c8bf68b4758c5be9dc478fe546fdf2c14f4abd0b7feb5b9c8`
- session：`caa2f0ace2e94f4cad476dc9f911508e`

结果：

```text
assert failed: __esp_system_init_fn_init_flash startup_funcs.c:118
Rebooting...
```

启动栈中可见 ISSI `0x9d6018` flash identity。coredump 写入也因 flash 配置
失败而失败。capture 为 135x240 黑帧。

状态：`FAIL`，失败在 flash init，早于 board/network。

## Cardputer Bruce 1.16

- firmware ID：`1897200000000002864`
- CDN SHA256：
  `a0e1346db08fdfe7adf4a8f206530fc9ed1a4e2f551d91512000d0a2889bee77`
- 静态分析：PASS
- runtime：`NOT RUN`

## 下一层根因

两个 C6 失败都在 flash 初始化：

- NanoC6 4 MiB 使用 GD25Q32 模型，仍触发 QIE loop；
- Nesso N1 16 MiB 使用 IS25LP128 模型，flash init 返回非 OK。

因此 C6 WiFi/BLE 不能从本样本得到“已进入网络阶段”的结论。下一步需要抓
QEMU m25p80 的具体 SPI command/status 序列，分别补 C6 controller 下的
GigaDevice 与 ISSI SFDP/status 语义。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| device_service_boot | `PASS` | 5 个 session 均创建并收集 serial/frame |
| Core2 visual | `PASS` | 非黑 Bruce UI |
| CoreS3 visual | `PASS` | 非黑 Firmware Launcher |
| StickS3 visual | `FAIL` | 黑帧，LittleFS/分区未完成 |
| C6 boot | `FAIL` | NanoC6/Nesso flash init assert loop |
| WiFi/BLE application behavior | `NOT RUN` | 没有进入网络功能 |
| real hardware | `NOT RUN` | 无真机 |

## 风险与回滚

- 所有 session 均 stop 且 `purge=0`，保留历史；
- 未执行真机烧录或不可逆设备操作；
- 截图和 serial 为 simulation-only；
- 若需回滚公开固件下载修复，使用
  `git revert f86101b64595a62c1f370a01355500dcd1519138`；
- C6 flash 修复尚未实现，因此没有源码回滚项。
