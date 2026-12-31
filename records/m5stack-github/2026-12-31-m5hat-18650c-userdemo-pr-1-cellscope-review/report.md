# 评审报告：M5HAT-18650C-V1.1-UserDemo PR #1（CellScope V1.0.0）

## 背景与范围

PR 将仓库从 Arduino/PlatformIO 示例替换为 ESP-IDF 5.5.4 + LVGL 9.6.0 的 CellScope 应用，
面向 StickS3 (K150) + HAT 18650C V1.1 (U080-V11)，新增 157 个文件（+11587/-1434），包括
应用源码、中文/英文文档、截图、CI 与一个 merged 固件 BIN。

## 阻塞项：干净源码无法按 README 构建

`main/CMakeLists.txt` 第 1 行：

```cmake
include(../app/sources.cmake)
```

ESP-IDF 在 `component_get_requirements.cmake` 中通过 `include(${__component_dir}/CMakeLists.txt)`
收集组件依赖，此时 `CMAKE_CURRENT_SOURCE_DIR` 为项目根目录，因此 `../app/sources.cmake`
解析到仓库上一级目录。实际文件位于 `<repo>/app/sources.cmake`，配置阶段直接失败：

```text
CMake Error at /.../repo/main/CMakeLists.txt:1 (include):
  include could not find requested file:

    ../app/sources.cmake
```

本地 ESP-IDF `v5.5.5`（`idf_component.yml` 允许 `>=5.5.4,<6.0.0`）复现；下载的 ESP-IDF
`v5.5.4` `component_get_requirements.cmake` 与本地 `v5.5.5` 版本逐字节相同，说明与补丁版本无关。
将第 1 行改为：

```cmake
include(${CMAKE_CURRENT_LIST_DIR}/../app/sources.cmake)
```

其余源码不改，`idf.py build` 通过，生成 `CellScope.bin` 949,488 B（app 分区 0x300000，余量 70%），
`project_version=V1.0.0`。

这是合入前必须修复的缺陷；同时建议清理或检查 `firmware/` 中预编译 BIN 与修复后源码构建产物的
来源一致性。

## 其他核对

- `firmware/SHA256SUMS` 与 BIN 实际 SHA-256 一致。
- merged BIN 头为 ESP32-S3、DIO、8 MB flash，分区表包含 `nvs`/`phy_init`/`factory`/`history`。
- 当前 CI：Formatting Check 成功；ESP-IDF Build Check 因宿主 runner 拉取
  `espressif/idf:v5.5.4` 镜像超时（`registry-1.docker.io`，exit 125）未进入编译，属基础设施故障。
- 新增的 ESP-IDF Build Check 在 `pull_request` 上于 self-hosted runner 内执行 PR 提供的
  CMake/源码；若组织不限制 fork PR 的执行权限，建议评估 runner 隔离或人工批准策略。
- INA226 直接读取分流/总线寄存器并按 10 mΩ 换算；AW32257 电流档位按板载 R7=30 mΩ 相对
  手册 33 mΩ 标称值换算为 546/682/955 mA，寄存器位定义与数据手册一致（代码级核对）。

## 虚拟设备验证

- 本机 Device Service 实时列表存在 `sticks3` profile：`supported=true`、`creatable=true`、
  `backend_ready=true`，runtime `esp32sim`，machine `m5stack-sticks3`，135×240，8 MB flash。
- 导入作者 merged BIN（`9bfb6d46...0351fca3`）创建会话，运行态启动成功；串口关键行见
  `evidence/serial-excerpt.txt`，无 panic/assert/重启。
- 通过 Device Service 注入 A/B 按键：完成语言选择、2200 mAh 容量、操作说明，长按 B 进入
  Monitor，再按 A 进入 Trend。帧图见 `evidence/*.png`。
- 虚拟 StickS3 未建模 HAT 上的 INA226/W32257，固件创建 HAT I²C 总线时亦提示 GPIO 8/0
  不可用；Monitor/Trend 显示 `I2C OFFLINE`，因此电池/充电/OTG 等功能无运行时证据。

## 未覆盖项

- 无实机 StickS3 + HAT 18650C V1.1，硬件验证 NOT RUN。
- HAT INA226/AW32257 的电压/电流读数、充电配置、OTG、保护、校准、电量计、健康度与历史
  NOT RUN（虚拟 profile 未建模）。
- IMU 旋转/手势与 ES8311 实际发声只确认初始化日志，未验证行为。
- 预编译 BIN 与修复后源码构建镜像是否对应未验证。
