# m5stack/esphome-yaml #139 TimerCamera 更新复核报告

## 1. 背景与目标

`m5stack/esphome-yaml#139`（`camera: clean diagnostics and update TimerCamera`，作者
`parker-int64`，head `c05d0da`）在 `#136` 之后继续整理相机 factory：

- 删除仅 Wi-Fi 相机使用的诊断 package 及其引用；
- TimerCamera 增加电池断电 + BM8563 定时唤醒；
- Improv BLE 保留，Bluedroid 分配迁到 PSRAM；
- ESP32 rev3.1 上把 Wi-Fi/lwIP 热路径移入 IRAM；
- 恢复 OV3660 的 AGC gain ceiling，交接上限 5 → 20 fps；
- 所有相机 factory 版本升到 ESPHome 2026.11.3。

作者声明：`esphome config`/`esphome compile` 对 7 个 factory 通过；没有烧录任何设备，
电池断电/唤醒与 BLE 配网仍需实机验证。

本次复核目标：确认构建声明与内存数字，判断新增的启动/运行时配置是否会破坏 TimerCamera
的启动路径；能运行时验证的部分优先用本机虚拟设备。

## 2. 结论

1. **构建声明可复现。** 7 个 factory 在 ESPHome 2026.11.3 下 `esphome config` 全部有效；
   `timer-camera.factory.yaml` 完整编译成功、无编译器 warning。DRAM `70,360 B`、
   IRAM `128,799 B` 与 PR 表格逐字节一致；总镜像 `1,364,971 B` 比表格多 128 B（构建
   时间戳/config 元数据级别），OTA 槽剩余 26%（`0x72ba0`）也与声明一致。
2. **`minimum_chip_revision: 3.1` 是阻断项。** 该值生成 `CONFIG_ESP32_REV_MIN_3_1=y`，
   二级 bootloader 在运行时检查芯片 revision。`timercamera` 虚拟 profile（型号
   `ESP32-D0WDQ6-V3`，ECO3）报告 `v3.0`，于是镜像在 app 之前循环复位：
   `E (4) boot_comm: chip revision check failed. Required >= v3.1, found v3.0.`
   TimerCamera-F/X 的官方文档同样标注 `ESP32-D0WDQ6-V3`，因此这不是某一块板子的偶发
   问题，而是 factory 镜像的准入门槛。
3. **门槛没有换来实际 IRAM 使用。** PR 镜像的 IRAM LOAD 段是
   `0x40080000 + 0x1f71f`，结束于 `0x4009f71f`，仍完全位于经典 128 KB IRAM 内；
   链接脚本虽然因 `sram1_as_iram` 把 IRAM 区域扩到 `0x2a000`（`0x400a0000` 起为 SRAM1
   窗口），但 `.iram0.text` 没有用到它（`_sram1_iram_len = 0`）。IDF 5.5.6 的
   `CONFIG_ESP_SYSTEM_ESP32_SRAM1_REGION_AS_IRAM` 也没有芯片 revision 依赖；其文档约束
   是“OTA 只更新 app 时，旧二级 bootloader 无法加载落在 SRAM1 扩展区的段”。
4. **去掉门槛后其余初始化路径可在 v3.0 上跑通。** 本地仅删除 `minimum_chip_revision`
   一行（保留 `sram1_as_iram`，未推送）重新编译后，同一 profile 能启动到
   `setup() finished successfully!`：两路 I2C、BM8563 读时、`esp32_camera` 组件、
   Wi-Fi AP、Improv BLE、`deep_sleep` 都完成了初始化。说明修复方向成立，剩余问题是
   门槛取值。
5. 建议把 `minimum_chip_revision` 改为 `"3.0"`（ESPHome 在 rev3.0 设备上运行时也明确
   提示用 3.0 以节省约 10 KB IRAM），或不设置；若确实有 rev3.1 批次，也不能把 3.1 作为
   共享 factory 配置的硬下限。

## 3. 环境与命令

- 主机：macOS arm64；ESPHome `2026.11.3`（`uv` venv，ESP-IDF `5.5.6` 已缓存）。
- PR head checkout：`m5stack/esphome-yaml` `c05d0da`；基线 `2ea8359`。
- Device Service：本机 `/api/v1`，`GET /devices` 显示 `timercamera`
  `supported=true, creatable=true, backend_ready=true`，`firmware_families` 含
  `generic-flash`，profile 警告为 “RTC wake and battery/power behavior remain
  unqualified”。

```bash
# 配置与编译（PR head）
esphome config examples/camera/*.factory.yaml
esphome compile examples/camera/timer-camera.factory.yaml

# 虚拟设备：artifact → firmware(merged) → session → serial
POST /api/v1/artifacts                      # firmware.factory.bin
POST /api/v1/firmware                       # {device_id: timercamera, kind: merged}
POST /api/v1/sessions                       # {device_id: timercamera, runtime: esp32sim}
GET  /api/v1/sessions/<id>/serial?offset=0&limit=262144
```

## 4. 证据

### 4.1 构建

| 项目 | PR 表格 | 本次实测 |
| --- | ---: | ---: |
| Static DRAM | 70,360 B | 70,360 B |
| Static IRAM | 128,799 B | 128,799 B |
| Total image | 1,364,843 B | 1,364,971 B |
| OTA slot free | 26% | 26%（`0x72ba0`） |

`firmware.factory.bin` 1,430,624 B，sha256
`67d7c765458c705e4196bdafa6e2891086a12dbff8a160005f90203ad1d4f7ac`；服务归一化到
4 MiB flash 后的 `firmware_id`/sha256 为
`4556ec3eaef5a1e3de73b9c8ee5962b3d65adf5312a52ebe52f690f51031c31d`。

### 4.2 串口：PR head（虚拟设备 session 7c22997c…）

```text
I (4) boot: ESP-IDF v5.5.6 2nd stage bootloader
I (4) boot: chip revision: v3.0
E (4) boot_comm: chip revision check failed. Required >= v3.1, found v3.0.
ets Jul 29 2019 12:21:46
rst:0x3 (SW_RESET),boot:0x13 (SPI_FAST_FLASH_BOOT)
...
```

262,144 字节采样内全部是同一段 bootloader 循环，没有 app 日志。

### 4.3 串口：main 基线（session 8edf6f2d…，2026.11.1 项目版本 + 2026.11.3 工具链）

```text
I (4) boot: chip revision: v3.0
[I][app:163]: ESPHome version 2026.11.3 compiled on 2026-12-14 17:04:55 +0800
[I][app:170]: ESP32 Chip: ESP32 rev3.0, 2 core(s)
[W][app:197]: Chip rev >= 3.0 detected. Set minimum_chip_revision: "3.0" under esp32 > framework > advanced to save ~10KB IRAM
[W][app:227]: Bootloader supports SRAM1 as IRAM (+40KB). Set sram1_as_iram: true under esp32 > framework > advanced
[I][app:130]: setup() finished successfully!
```

同一 profile 可进入 app，说明虚拟设备/工具链本身能启动 ESPHome 相机固件；PR head 的失败
发生在 app 之前。

### 4.4 串口：仅去掉 revision 门槛的本地变体（session e2b89e14…，未推送）

```text
I (4) boot: chip revision: v3.0
[D][bm8563:060]: Read time: 2024-1-1 2, 0:0:0
[D][cam_ctl:093]: applied OV3660 settings at 640x480
[D][improv_ble.component:320]: Setting Improv to start
[D][deep_sleep:026]: Not scheduling; no run duration configured
[I][app:130]: setup() finished successfully!
[D][esp32_ble:654]: Enabling
```

变体仅删除 `minimum_chip_revision: 3.1` 及其注释，保留 `sram1_as_iram`、
Wi-Fi/lwIP IRAM 选项和 `esp32_ble: use_psram`；`esphome config` 通过，编译产物
`1,410,415 B`（revision 下限回落到 0.0，故体积与 PR head 不可直接比较），factory.bin
sha256 `307f4af47f99361f1dfed9b9e2e30c0a097907b99a349c0ba21124eb7b4d5a3d`。

### 4.5 为什么门槛不是 SRAM1 的必需条件

- `sdkconfig.timer-camera`：`CONFIG_ESP32_REV_MIN_3_1=y`、
  `CONFIG_ESP_SYSTEM_ESP32_SRAM1_REGION_AS_IRAM=y`、
  `CONFIG_ESP_WIFI_IRAM_OPT=y`、`CONFIG_ESP_WIFI_RX_IRAM_OPT=y`、
  `CONFIG_LWIP_IRAM_OPTIMIZATION=y`、`CONFIG_BT_ALLOCATION_FROM_SPIRAM_FIRST=y`、
  `CONFIG_BT_BLE_DYNAMIC_ENV_MEMORY=y`。
- `readelf -l firmware.elf`：IRAM LOAD `VirtAddr 0x40080000 FileSiz 0x1f71f`，
  `_iram_end = 0x4009f720`，`_sram1_iram_start = 0x400a0000`。
- IDF 5.5.6 `components/esp_system/port/soc/esp32/Kconfig.memory`：
  `ESP_SYSTEM_ESP32_SRAM1_REGION_AS_IRAM` 仅依赖 `!ESP32_TRAX`，无 revision 依赖；
  文档 `docs/en/api-guides/performance/ram-usage.rst` 说明约束是二级 bootloader 版本
  （V5.1 起支持），并警告 OTA 只更新 app 时旧 bootloader 无法加载落在扩展区的段。
- TimerCamera-F/X 官方文档：MCU 为 `ESP32-D0WDQ6-V3`（ECO3），与虚拟 profile 报告的
  `v3.0` 一致。

### 4.6 其余改动的代码级观察（未运行时验证）

- `ov3660-controls.yaml` 的 AGC 修复：`esp32_camera` 在 setup 中以
  `(gainceiling_t) agc_gain_ceiling_` 调 `set_gainceiling()`；OV3660 驱动的
  `set_gainceiling` 会把枚举值当作 10-bit 上限直接写 `0x3A18/0x3A19`，
  `2X = 0` 即 `0x0000`（1x），驱动 init 表写的是 `0x00F8`。`on_boot` priority 550
  在 `esp32_camera` 的 DATA (600) 之后执行，`cam_apply` 脚本此时用
  `set_reg(0x3A18/0x3A19, 0x00F8)` 恢复默认值，顺序成立。
- `deep_sleep.enter` 的 `sleep_duration` 在 2026.11.3 中是 templatable；
  `bm8563.start_timer` 的 `duration` 单位是秒（代码传 `minutes * 60`），随后
  `sleep_duration` 传毫秒（`minutes * 60000`），单位匹配。GPIO33 断电前先武装 RTC
  定时器，顺序与 TimerCam-arduino `Power_Class::timerSleep` 一致。
- 删除的诊断 package 包含 Wi-Fi Signal、IP/SSID/MAC 文本实体和内温 sensor；仓库内已无
  旧 `wifi-diagnostics.yaml` / `wifi-s3-diagnostics.yaml` 引用。这是有意的实体移除，
  发布说明应提及。

## 5. 影响面与建议

- 影响面：只有 TimerCamera 配置新增了 revision 门槛；其他 6 个 factory 的版本/prj 改动
  不受影响，配置均通过。
- 直接建议：将 `minimum_chip_revision` 改为 `"3.0"` 或不设置，再重跑 `config`/`compile`
  并在 rev3.0 实机确认 `boot: chip revision: v3.0` 能进入 app。
- 若保留 `sram1_as_iram`，当前镜像并未使用 SRAM1 窗口；一旦后续 IRAM 增长越过
  `0x400a0000`，就落入 IDF 文档中的 OTA 旧 bootloader 风险，需要在发布说明中明确
  出厂/串口烧录与 OTA 的差异，并做 OTA 回滚验证。
- 不建议把 `minimum_chip_revision: 3.1` 作为“启用 SRAM1”的手段：IDF 没有这个依赖，
  而且它会把 rev3.0 设备挡在 bootloader 阶段。
- 回滚方式：回退该 PR 即回到 `main` 的启动路径；单独回滚时仅删除
  `minimum_chip_revision` 与 `sram1_as_iram` 两行即可恢复旧 IRAM 布局。

## 6. 未覆盖项

- hardware `NOT RUN`：电池断电/BM8563 唤醒、Improv BLE PSRAM、OV3660 AGC 暗光效果、
  20 fps 交接、实际 Wi-Fi 吞吐与内存余量。
- 虚拟设备无 OV3660 模型：基线和新变体都输出 `camera sensor not ready`，约 11 s 后
  `task_wdt`（两套镜像一致），因此相机取流与画面 `NOT RUN`，不能据此判断 AGC/帧率改动。
- 未验证作者手上的 TimerCamera 实际 revision；若为 3.1，本问题表现为“混合批次兼容性”，
  仍需按最低批次设计。
- 未覆盖 TimerCamera-F 光学版本与其他 PCB 变体；未做真实 Home Assistant 配网/取流。

## 7. 复现

1. checkout `parker-int64/esphome-yaml` `feat/camera-ha-controls` @ `c05d0da`；
2. `esphome compile examples/camera/timer-camera.factory.yaml`（2026.11.3）；
3. 把 `firmware.factory.bin` 以 `merged` 方式导入本机 Device Service 的 `timercamera`
   profile，创建 `esp32sim` 会话，读取串口；
4. 观察 bootloader 的 revision check 与 `rst:0x3` 循环；
5. 对照：同 profile 导入 `main` @ `2ea8359` 构建的同配置镜像，应进入 app。
