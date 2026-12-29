# m5stack/M5HAL #6 v2 API 更新评审报告

## 背景

- 来源：<https://github.com/m5stack/M5HAL/pull/6>，作者 ainyan03，状态 OPEN，无 issue comment / review。
- PR head `1469663a5dac43d2b3322db71f66971ac9b3debe`，base `v2 @ f48949bd44d7e28011f67908df618849dd3b55be`。
- 变更：4 个提交，325 个文件，+43,557 / -3,327。`src/lhal`、`impl/lhal`、`src/lhal_if` 与 `test/` 之外有 55 个文件变更；
  其余为 LovyanHAL `develop` `67357f2` 同步。
- 主要声明：修复 ESP-IDF v6 上 ESP32-S3/C2/C3/C6/early H2 的 SPI 启动；新增寄存器级 SPI backend（ESP32/S3）、
  Dual/Quad SPI、流式显示/2D blitter/CO5300、触摸驱动、`AutoBoard` 探测（Core/Core2/CoreS3/CoreP4X/Tough/StopWatch）、
  bus/UART/remote 超时与错误处理；ESP-IDF 组件最低版本提高到 5.1。

## 结论

- 状态：`PARTIAL`（virtual-device validation + host-level test + build + code-level verification；`hardware validation` NOT RUN）。
- 未发现阻塞性功能缺陷。同步目录与上游逐字节一致，A/B 接口哈希匹配；本机 ESP-IDF 6.1 esp32s3 构建与虚拟
  CoreS3 最小 probe 运行通过；框架 fake 测试与静态检查全绿；PR CI 最终 45 项检查全部通过。
- 一项测试观察：`StreamRxDeadline.Unmonitored` / `.Monitored` 在本机 macOS 上失败，插桩定位为测试的
  `sleep_for(65ms)` 在 macOS 上实际耗时约 104ms，超过了请求候选的 100ms admission；在 Linux CI 通过。
  建议放宽测试的 admission/时间假设，或确认不同宿主的计时行为。
- 一项非阻塞日志观察：板卡探测期间出现 6 次 `i2c.master: this port has not been initialized`，
  来自 ESP-IDF `i2c_master_get_bus_handle()` 对未初始化端口的查询（`resolvePortOf` 扫描端口时触发）；
  后续 board/display 初始化仍成功。可在上游评估是否避免扫描未占用端口。

## 代码/配置核查

- 入口与配置：`src/M5HAL_v2.hpp` 将共享 entry body 包一次 guard，`m5_hal_config.hpp` 在 entry common 已包含时给出
  “必须先包含 `<M5HAL_v2.hpp>`” 的显式错误；新增 `M5HAL_CONFIG_DISPLAY_ESP_LCD`、
  `M5HAL_CONFIG_PLATFORM_ESP32_SPI`、MUX 配置转发，旧 `M5HAL_CONFIG_I2C_SOFTWARE_STALL_LIMIT_DEFAULT_US`
  显式拒绝。与提交说明中的 breaking changes 一致。
- 构建：`CMakeLists.txt` 按 IDF 组件 target 存在性追加 `esp_driver_ledc`；ESP32-P4 时追加
  `esp_lcd`/`esp_driver_ppa`/`esp_mm`/`esp_hw_support`。`idf_component.yml` 将 `idf` 下限改为 `>=5.1`。
- 注册拆分：`peripherals.cpp` 将 kind registrar 拆为 `registerLocalPortable`/`registerLocalLogical`/`registerLocalSlave`，
  并抽取共享的 ESP-IDF slave provider/acquire/close/query 模板；失败路径保留 controller claim 释放。
- 示例与 CI：`build-check-idf.yml` 新增 `idf-consumer`（启用 component manager 解析 M5HAL 依赖）；
  `build-check-pio.yml` 新增 15 个 fake 测试环境；`fuzz.yml` 去掉 M5Utility checkout 并将 fuzz 默认预算与 weekly 对齐，
  fuzz 脚本为 crash 最小化补上时长/超时限制，`fuzz_bytecode_receive` 补 `setDelayUsFn` 防止未 hook 的 DelayUs 真睡。
- 同步核查：`.upstream-sync.json` 的 `upstream_head_sha=67357f2...` 可解析且等于 lovyan03/LovyanHAL 当前
  `develop` head；322 个同步文件全部逐字节一致；14 个 `fixed_abi_sha256` 全部匹配。

## 执行与证据

### 主机测试

- `pio test -e test_native -e test_native_ndebug`：2311 用例，2307 通过、2 失败、1 skipped（macOS arm64，Apple clang 21）。
  失败用例仅 `v2/native/remote/test_mux_remote` 的 `StreamRxDeadline.Unmonitored`、`.Monitored`。
  单独重跑该套件：312 用例，309 通过、2 失败。
- 临时插桩（已回退）记录：`pump()` 首次 `sleep_for(65ms)` 实际耗时约 104ms；
  服务端 pending stream 收到的 admission interval 为 99993us（100ms），在首次 poll 时已剩余 0，返回 TIMEOUT_ERROR。
- 框架 fake 全部 15 环境：`pio test ...` → 613 用例全部通过，包括 `test_native_espidf_fake_spi_master`、
  `test_native_espidf_fake_uart(_idf6)`、I2C gen4/gen5、SPI slave、registry gate、Arduino fake 等。
- 静态检查：`check-docs.py`、`check-config-macros.py`、`check-obsolete-api.py`、`check-spec-api.py` 全部 exit 0；
  variant selection / resource-domain stub PASS；v0 non-ESP rejection 与 I2C hook access fence PASS。

### 本机构建

- ESP-IDF 6.1（`~/Documents/esp-idf-6.1`，xtensa-esp-elf 15.2.0）：
  `test/idf_component_build` 的 `idf.py set-target esp32s3 build` PASS（M5HAL PR head + M5Utility main sibling，`IDF_COMPONENT_MANAGER=0`）。
- 最小 probe 固件（`code/fw-probe/`）：`idf.py set-target esp32s3 build merge-bin` PASS；
  merged bin 447,232 bytes，SHA256 `56517bf0...17e35f`。

### 虚拟设备

- 设备：Device Service `cores3`（esp32sim，display profile）；导入 probe 固件（normalized 16 MiB flash image，
  firmware SHA256 `ffafd2a0...06eeed`）并创建会话。
- 串口：`M5HAL_PROBE_BEGIN status=1 name=M5Stack CoreS3 board=10 panel=1 touch=2 err=`；
  `M5HAL_PROBE_DRAW clear=0 rect=0 backlight=0 display=1 backlight_count=1`。
- 首帧：320x240 PNG（813 bytes，SHA256 `dc42999c...6e101`），背景与中心矩形两块区域可见。
- 结论：在 ESP-IDF 6.1 下，PR 的 `AutoBoard`/CoreS3 board begin、面板探测、`fillRect` 与背光路径在虚拟 CoreS3 上可运行。
- 边界：触摸只到 Ready，未注入输入；面板被识别为 `Ili9342Default`（未走 ILI9342E read-back 路径）；
  `panel=1`、`touch=2` 为 `SlotState` 枚举值（Ready）。

### PR CI（同一 head 快照）

- 45 项全部 pass：ESP-IDF 5.1 esp32、5.5/6.0 全矩阵（含 esp32s3/c2/c3/c6/h2/h21/h4/p4）、idf consumer esp32/c5、
  ESP-IDF 5/6 checks、native-fuzz、Formatting Check (src/impl)、Arduino Lint、API surface、coexistence、
  Native:Build 与 arduino checks 等。
- `native checks` 聚合 job 随后也完成并通过。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 本机 IDF 6.1 esp32s3 组件构建 + probe 固件构建；PR CI 全 IDF 矩阵 pass |
| virtual-device validation | PARTIAL | CoreS3 AutoBoard/显示/背光运行 PASS；触摸输入、其他板卡与外设路径 NOT RUN |
| host-level test | PARTIAL | 框架 fake 613/613 PASS；test_mux_remote 新增 2 个用例在 macOS 因睡眠精度/admission 时序失败 |
| static/code-level verification | PASS | 静态检查全绿；同步 322/322 与 ABI 14/14 一致；55 个非同步文件 review |
| hardware validation | NOT RUN | 未使用实机 |

## 验证边界

- 未复验作者声明的实机结果（CoreS3 / StopWatch，IDF 5.5.4 / 6.1.1）。
- 虚拟设备只运行了 CoreS3 最小 probe，未覆盖 Core2/Tough/StopWatch/CoreP4X、ILI9342E、CO5300、CST9217、
  Dual/Quad SPI、流式显示、blitter、UART/remote 运行时。
- 未逐行审计上游同步的 4.2 万行；依赖上游文件一致性与 PR CI。
- PR CI 的 `native checks` 聚合 job 在首轮快照为 pending，后确认通过。

## 风险与回滚

- 评审只读：未修改 PR 分支、未 push、未关闭 PR。
- 本机工作副本与构建产物位于本地 workspace，记录中只保留脱敏日志、probe 源码与首帧图片。
