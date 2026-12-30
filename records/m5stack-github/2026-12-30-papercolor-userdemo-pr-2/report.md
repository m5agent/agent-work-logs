# M5PaperColor-UserDemo PR #2 复核报告

## 1. 对象与背景

- 条目：https://github.com/m5stack/M5PaperColor-UserDemo/pull/2
  "feat: add M5Stack PaperColor Max (C164) support"（作者 thomas-top）
- Head：`3cb30759fd14483873614080c6c949e90d691b2b`
- Base：`884a7b7ebe1d5f1ca55c0dc4864f7708636677ea`
- 变动范围：49 个文件（+9013/-1365），新增 C151/C164 自动板型检测、C164 1200×1600 PV61522
  显示路径、电源/充电/RTC 唤醒、AHT20/SPA06 传感器、1-bit SDMMC、按键手势、默认相册、Web
  模型感知配置与 EzData 流式图片；更新 M5GFX/M5Unified 子模块与 M5PM1 依赖。
- PR 状态：OPEN，无已有评论；本次只读评审并发布一条英文回复。

## 2. 结论

整体结论为 `PARTIAL`：

1. C151 回归路径可用：PR head 用 ESP-IDF 5.5.5 构建通过；导入本机 Device Service 的
   `papercolor`（C151）profile 后能检测到 `board_M5PaperColor` 并完成首启画面显示。
2. 发现一处明确的 C164 代码缺陷（代码级核对，未在 C164 运行时复现）：
   `main/hal/hal.cpp:190` 把 SPA06 的 12 位系数 `c31` 解析为
   `((b[18] & 0x0F) << 8) | b[19]`，但 SPA06-003 系数寄存器 0x22..0x24 的打包是
   `c31 = (0x22 << 4) | (0x23 >> 4)`、`c40 = ((0x23 & 0x0F) << 8) | 0x24`。
   当前实现把 0x23 同时用于 `c31` 低 8 位与 `c40` 高 4 位，并丢弃 0x22 的高 4 位，导致
   `max_spa06_read()` 的气压补偿多项式 `t_sc * p_sc^3 * c31` 项错误，PaperColor Max 的
   气压/环境数据可能明显偏离真实值。
3. 次要观察：`max_spa_measure()`（`main/hal/hal.cpp:231`）在轮询 `TMP_RDY`/`PRS_RDY`
   超时后又额外 `vTaskDelay(wait_ms)`；代码注释说明本机样品不会拉高 ready 位，因此每次
   温度/气压读取约耗时 2×数据手册时间（约 230 ms / 308 ms），建议记录轮询已耗时而不是重复等待。
4. 未发现 C151 启动路径的阻断问题；其余 C164 专用路径无法在现有虚拟设备/实机执行。

建议修复（`main/hal/hal.cpp:190`）：

```cpp
c.c31 = sext12(((int32_t)b[18] << 4) | (b[19] >> 4));
c.c40 = sext12(((b[19] & 0x0F) << 8) | b[20]);
```

核对基准（公开资料）：

- M5Stack M5Unit-ENV `unit_SPA06_data.hpp` `parse_coeffs()`：
  https://m5stack.github.io/M5Unit-ENV/unit___s_p_a06__data_8hpp_source.html
- Paparazzi `spa06.c` `parse_calib_data()`：
  https://raw.githubusercontent.com/paparazzi/paparazzi/master/sw/airborne/peripherals/spa06.c

## 3. 环境与证据等级

- 主机：macOS；ESP-IDF `v5.5.5`（`idf.py set-target esp32s3` / `idf.py build`；PR README
  目标为 v5.5.7，本机 5.5.7 安装缺少 esp32s3 工具链）。
- 虚拟设备：本机 Device Service `papercolor` profile（esp32sim board
  `m5stack-papercolor`，400×600 E Ink Spectra 6，8 MiB PSRAM，16 MiB Flash）。
- 证据等级：
  - `virtual-device validation`（C151 启动、板型检测、首启画面显示）
  - `host-level test`（纯辅助逻辑编译运行检查）
  - `code-level verification`（SPA06 系数解析核对与构建）
- 未改上游仓库、未 push、未关闭 PR、未操作物理设备。

## 4. 执行与结果

### 4.1 构建

- `idf.py build` exit 0；`paper_color.bin` `0x39fe40` bytes（3,800,640 B），
  最小 app 分区 `0x9f0000`，剩余 `0x6501c0`（64%）。
- `paper_color.bin` SHA-256：
  `5464202f992a6ead6db383a13c0f147bb314957a54f95a379571d5e7c6b4428b`
- 合成 16 MiB merged 镜像（bootloader 0x0 / partition 0x8000 / app 0x10000 / storage 0xa00000）
  SHA-256：
  `fa66ca5c0d726bb48f4bd91163d6469cd9a95152f504f258ff172b15c25f860a`
- 构建告警：`app_server.cpp` 的 `httpd_uri` 缺失字段初始化、`hal_storage.cpp` 的
  `spi_bus_config_t` 缺失字段初始化与未使用变量、`app_manager.cpp` 的未使用
  `g_ap_auto_off_timer`；无新增编译错误。

### 4.2 虚拟设备（C151）

- 通过 Device Service 上传 merged 镜像并按 `device_id=papercolor` 合成固件
  （firmware ID 与 merged SHA-256 相同）。
- 会话 `7924206db7c64159a41e199bd3c9f8e5` 启动后串口输出：
  `M5GFX: [Autodetect] board_M5PaperColor`、
  `Hal: Display: board=28 rot=3 logical=600x400`、
  `Hal: Canvas: ... size=600x400 rot=0 depth=16 psram_free=7180832`、
  `Settings loaded: rot=1 ...`、`AppMgr: First boot guide display result: 1`、
  `Hal: Event: Refresh complete`。
- 抓帧为 400×600 PNG（6,691 bytes，SHA-256
  `92b8a04bee79295ee0b6c990a9aa525911148cb9c29d0107c64592b26c1d3571`），画面为
  PAPER COLOR 首启引导图（“Press to ON”）。
- 首启引导完成后固件按设计调用关机，会话最终 `stopped`，`stop_reason=guest_poweroff`；
  串口无 panic/abort/watchdog。完整摘录见 `evidence/serial-boot-guide-excerpt.txt`。

### 4.3 主机辅助检查

- 使用 `code/host-helper-checks.cpp` 以系统 C++11 编译运行，覆盖：
  `add_minutes_to_datetime` 跨年/闰年、`next_wake_after_anchor` 跳过期、`clamp_rotation_for_model`、
  `rotation_is_portrait`、`max_gesture::StateMachine` 单次点击与长按超时阈值基本流程，全部通过。

### 4.4 代码核对（SPA06）

- `main/hal/hal.cpp:178-191`：从 0x10 起读取 21 字节到 `b[0..20]`。
- `b[18]=0x22`、`b[19]=0x23`、`b[20]=0x24`。按数据手册/官方驱动：
  `c31 = (0x22 << 4) | (0x23 >> 4)`，`c40 = ((0x23 & 0x0F) << 8) | 0x24`。
- PR 第 190 行写成 `c.c31 = sext12(((b[18] & 0x0F) << 8) | b[19])`，第 191 行
  `c.c40` 与官方一致。修改第 190 行即可消除 `c31` 解析错误。
- 该 `pressureRead()` 只用于 MAX 的 EzData 环境字段（`main/hal/ezdata/hal_ezdata.cpp:854-859`），
  不影响 C151 功能，也不影响本 PR 的 1200×1600 显示/图片路径。

## 5. 未覆盖项与边界

- **hardware validation：NOT RUN**。硬件测试台实时 overview 只有 5 个节点
  （matrix、corep4、sticks3、stopwatch、1 个离线未分配节点），没有 PaperColor/PaperColor Max
  实机；未执行烧录、实际面板、PM1 充电、RTC 唤醒、SDMMC 或传感器读数。
- **C164 虚拟设备验证：NOT RUN**。本机 `/api/v1/devices` 实时列表中有 `papercolor`
  （C151，400×600 E Ink Spectra 6），没有 `papercolor-max`/C164 profile；模拟器的 PV61522
  面板、AHT20/SPA06、SDMMC、Max PM1 电源/RTC 路径无法触发，因此 C164 专用分支只做了代码级核对。
- **C151 二次启动后的 Web UI / EzData / 按键 / 传感器 / 低功耗**：NOT RUN。虚拟 Flash 首次启动
  执行首启引导并按设计关机，未注入跳过首启的 NVS；PR 自述的实机回归测试无法在本地独立复现。
- **PR 自述的 host-side 单元测试**：仓库内未包含测试工程，本次只运行了自建的辅助逻辑检查，
  未重复 PR 作者私有测试套件。
- **CI 失败项**：`forward` workflow（`wecom-digest-forward.yml`）失败属于仓库事件转发基础设施，
  与本次固件/代码改动无关；`Formatting Check (./)` 通过。

## 6. 风险与回滚

本次为只读评审，未修改上游仓库、未影响临时构建目录以外的文件；设备侧操作仅在本机虚拟
Device Service 上创建并自动结束一个 `papercolor` 会话，未操作硬件。临时构建目录可清理。
