# M5GFX #465 评审报告：ESP32 默认 SPI host 选择

## 1. 背景与现象

PR 标题：`spi: keep SPI3_HOST as ESP32 default host when VSPI_HOST is undefined`，作者 ainyan03，
base `develop`，head `3ad8c56`。PR 描述的症状（并链接上游 issue `lovyan03/LovyanGFX#1032`）：
经典 ESP32 在 Arduino-ESP32 4.0.0（ESP-IDF 6.1.1）下，显式把面板放在 `SPI2_HOST` 后
`init()` 返回成功、背光正常，但屏幕全黑，所有面板寄存器读回 0；同一固件在 Arduino-ESP32
2.0.17 上正常。作者给出的机制：`default_spi_host` 落到 `SPI2_HOST`，`spi::init()` 命中
`spi_host == default_spi_host`，于是对 Arduino 全局 `SPI`（ESP32 上是 VSPI）调用
`SPI.begin()`，把 `SPI2_HOST` 的引脚经 GPIO matrix 路由到 VSPI 信号。

本记录只评审这个 PR，不修改上游代码、不 push、不关闭 PR。

## 2. 根因

改动的两个判断（base）：

- `src/lgfx/v1/platforms/esp32/common.inl:970-977`：`default_spi_host`
- `src/lgfx/v1/platforms/esp32/Bus_SPI.hpp:138-146`：`Bus_SPI::config_t::spi_host`

```cpp
#if defined (VSPI_HOST)
  static constexpr int default_spi_host = VSPI_HOST;
#elif defined (SPI3_HOST)          // 永远为假：SPI3_HOST 是 enum 值
  static constexpr int default_spi_host = SPI3_HOST;
#else
  static constexpr int default_spi_host = SPI2_HOST;
#endif
```

ESP-IDF 6.1 的 ESP32 头文件布局：

- 通用头 `components/esp_hal_gpspi/include/hal/spi_types.h:20-28` 定义 enum
  `SPI1_HOST/SPI2_HOST/SPI3_HOST`，**不定义** `VSPI_HOST`/`HSPI_HOST`。
- 芯片专用头 `components/esp_hal_gpspi/esp32/include/hal/spi_types.h:15-17` 才定义
  `#define HSPI_HOST SPI2_HOST` / `#define VSPI_HOST SPI3_HOST`，并通过
  `#include_next "hal/spi_types.h"` 引入通用头。

ESP-IDF 6.1 的编译命令（取自本记录构建的 `compile_commands.json`）把通用目录放在前面：

```
-I<IDF>/components/esp_hal_gpspi/include
-I<IDF>/components/esp_hal_gpspi/esp32/include
```

因此 `#include "hal/spi_types.h"` 解析到通用头，`VSPI_HOST` 未定义；`SPI3_HOST` 是 enum
值，`defined (SPI3_HOST)` 恒假，默认值落到 `SPI2_HOST`。

补充：这不是 Arduino-ESP32 4.0.0 独有的路径。纯 ESP-IDF 6.1 构建的 include 顺序同样如此，
develop 在纯 IDF 6.1 下也选择 SPI2（见第 5 节预处理与运行时证据）。Arduino-ESP32 的差异在于
`spi::init()` 里还有 `SPI.begin()` 这一层，会把 `SPI2_HOST` 的引脚错误路由到 VSPI。

## 3. 改动

PR 只改两个文件：

- `common.inl`：在 I2C 版本判断之后新增 `#if __has_include(<esp_idf_version.h>) #include <esp_idf_version.h> #endif`，
  并把死分支 `#elif defined (SPI3_HOST)` 换成
  `#elif defined (ESP_IDF_VERSION_MAJOR) && (ESP_IDF_VERSION_MAJOR >= 5)`，选择 `SPI3_HOST`。
- `Bus_SPI.hpp`：同样的判断替换（该文件本身已包含 `<esp_idf_version.h>`）。

与上游 `lovyan03/LovyanGFX#1036` 的 diff 逐行对比，除 git index 缩写外内容一致。

## 4. 环境

- 主机：macOS arm64。
- ESP-IDF `v6.1`（`fff9895c82d744c7237be8847347bdd1b07c6643`），
  `xtensa-esp32-elf-g++ 15.2.0 (crosstool-NG esp-15.2.0_20251204)`。
- 库：M5GFX 作为 ESP-IDF component，develop `67464f7` 与 PR head `3ad8c56` 各一棵工作树。
- 虚拟设备：本机 Device Service 的 `atom-echo` profile（ESP32-PICO-D4，`esp32sim` 运行时），
  仅虚拟设备，无实机。
- Arduino 交叉验证：Arduino-ESP32 3.3.13（ESP-IDF 5.5），`esp32:esp32:esp32`。

## 5. 构建与运行时证据

### 5.1 ESP-IDF 6.1 探针

`code/idf/` 是同一份探针工程：`check_normal.cpp` 与 `check_shadow.cpp` 分别断言
`Bus_SPI::config_t{}.spi_host` 的值（`EXPECT_NORMAL` / `EXPECT_SHADOW` 由 CMake 定义），
`main.cpp` 用默认 `config_t` 初始化一个 `Bus_SPI`（SCLK 14 / MOSI 13 / MISO 12），
然后打印 host、`init()` 结果和 `GPIO_FUNC14/13/12_OUT_SEL_CFG_REG`。

```
idf.py -B build_base -DM5GFX_COMPONENT_DIR=comp_base -DEXPECT_NORMAL=1 -DEXPECT_SHADOW=1 build   # PASS
idf.py -B build_head -DM5GFX_COMPONENT_DIR=comp_head -DEXPECT_NORMAL=2 -DEXPECT_SHADOW=2 build   # PASS
```

develop 用 `EXPECT_NORMAL=2` 构建会失败：

```
check_normal.cpp:2:54: error: static assertion failed: unexpected default host with normal IDF 6 headers
```

说明真实 IDF 6.1 头文件下 develop 的 `config_t::spi_host` 是 1（SPI2），head 是 2（SPI3）。

`check_shadow.cpp` 在包含 `driver/spi_master.h` 后 `#undef VSPI_HOST`，模拟芯片专用头被
通用头遮蔽的状态；develop 结果为 1，head 为 2，与 PR 的判断一致。

### 5.2 预处理：`common.inl` 的实际选择

`lgfx_v1_platforms.cpp` 是包含 `platforms/esp32/common.inl` 的库翻译单元。用构建产物的
`compile_commands.json` 以 `-E` 预处理两版：

```
# base (develop)
static constexpr int default_spi_host = SPI2_HOST;

# head (PR)
static constexpr int default_spi_host = SPI3_HOST;
```

即两个改动点都按预期生效，不只 `config_t`。

### 5.3 虚拟设备 A/B

把两版 app 合并成 4 MB 镜像，导入本机 Device Service 后在 `atom-echo`（`esp32sim`）运行，
抓取 UART0：

| revision | serial |
| --- | --- |
| develop `67464f7` | `M5GFX465 host_normal=1 host_shadow=1`<br>`M5GFX465 bus_host=1 init=1 sclk14=256 mosi13=256 miso12=256` |
| head `3ad8c56` | `M5GFX465 host_normal=2 host_shadow=2`<br>`M5GFX465 bus_host=2 init=1 sclk14=63 mosi13=65 miso12=64` |

启动日志显示 `ESP-IDF: v6.1`，镜像正常引导并执行 `app_main()`。head 的 63/65/64 是
`VSPICLK_OUT_IDX` / `VSPID_OUT_IDX` / `VSPIQ_OUT_IDX`；develop 的 256 表示 IO_MUX 直连
（HSPI 引脚功能）。这与作者在 Arduino-ESP32 4.0.0 实机上报告的 256 对 63/65 一致。

镜像 SHA256（合并后）：head `8aa3e34289f24423327e224d49d6d308646ffd30c094babb51d2c75117c50061`，
develop `8644d1d9fc87933ddaf16ecc6296ac45869584c5cf089401a99ebf04d7781b02`。
app 镜像 SHA256：head `f9fbf533...`、develop `92685964...`（完整值见 `evidence/build-idf.txt`）。

### 5.4 Arduino-ESP32 3.3.13 编译期 A/B

`code/arduino/` 三个 sketch 断言 `Bus_SPI::config_t{}.spi_host`：

| build | 条件 | 结果 |
| --- | --- | --- |
| head，正常头 | `VSPI_HOST` 由芯片专用头定义 | SPI3，通过 |
| develop，正常头 | 同上 | SPI3，通过（与 head 代码尺寸相同：291074 B） |
| head，`#undef VSPI_HOST` | 模拟遮蔽 | SPI3，通过 |
| develop，`#undef VSPI_HOST` | 模拟遮蔽 | SPI2，通过（复现旧值） |

这说明同一预处理判断在 Arduino 工具链下的行为与 IDF 6.1 一致；正常头路径两版没有差别。

### 5.5 上游与 CI

- PR head CI 全绿（37 个 check），包含 `esp32:esp32:esp32 (4.0.0)` 与 IDF 6.0.2 的构建，
  但这些 job 只编译、不运行。
- 本地 diff 与上游 `LovyanGFX#1036` 内容一致。

## 6. 影响面与兼容性

- ESP32 + IDF 6.x：默认 host 从（错误的）SPI2 回到历史默认 SPI3；显式设置 `SPI2_HOST`
  的用户不再命中 `default_spi_host`，`spi::init()` 不再调用全局 `SPI.begin()` 去路由
  SPI2 引脚，符合预期。
- ESP32 + IDF 4.x/5.x：`VSPI_HOST` 正常定义，仍走第一个分支，行为不变；本记录在
  Arduino 3.3.13（IDF 5.5）上确认正常头下两版都选 SPI3。
- 非 ESP32 目标：整段判断被 `!defined (CONFIG_IDF_TARGET) || defined (CONFIG_IDF_TARGET_ESP32)`
  排除，不受影响。
- 没有 `<esp_idf_version.h>` 的极旧环境仍回退 SPI2（与改动前一致）。

## 7. 未覆盖项

- 实机：`NOT RUN`。
- Arduino-ESP32 4.0.0 运行时：`NOT RUN`。本机 arduino-cli 只有 3.3.13（IDF 5.5），4.0.0 未安装；
  CI 只构建。作者报告的 4.0.0 实机结果未在本环境复现；本记录的运行时结论来自纯 IDF 6.1 镜像，
  覆盖“默认 host 选择 + 总线引脚路由”，不覆盖 Arduino 全局 `SPI` 对象与 4.0.0 的交互。
- 面板/显示链路：`NOT RUN`。探针只调用 `Bus_SPI::init()` 并读 GPIO matrix 寄存器，未接面板、
  未 `display.init()`、未写帧，因此不声称“屏幕能亮”。
- IDF 6.0/6.2 与其他目标：`NOT RUN`（6.0.2 仅 CI 构建）。
- 上游 `LovyanGFX#1036` 的合并状态不在本记录范围。
