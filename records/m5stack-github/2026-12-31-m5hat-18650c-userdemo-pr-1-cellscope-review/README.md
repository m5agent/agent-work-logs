# M5HAT-18650C-V1.1-UserDemo PR #1 CellScope review

- 日期：`2026-12-31`
- 结果：`PARTIAL`（`virtual-device validation` 仅覆盖启动/引导/页面导航；源码干净构建 `FAIL`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5HAT-18650C-V1.1-UserDemo/pull/1
  「feat: add CellScope V1.0.0 for StickS3 and HAT 18650C V1.1」，作者 `SpongeBobXxxDdddd`，英文，OPEN，
  评审时无 comments/reviews
- 源码版本：head `e26789ec6ea4b6ad55976b11a8499c60de8cd611`（base `172fbb34581b81d4750ea52473d5b5e54c55be6c`；157 文件，+11587/-1434）
- 环境：macOS 主机；ESP-IDF `v5.5.5`（另核对 `v5.5.4` 同源 CMake 脚本）；本机 Device Service `sticks3` profile（esp32sim `m5stack-sticks3`，135×240 ST7789P3，8 MB flash）；无实机

## 结论

PR 自带 merged BIN 校验和与 `SHA256SUMS` 一致，且在虚拟 StickS3 上完成 ESP-IDF 启动、
首次引导流程与 Monitor/Trend 页面渲染，串口无 panic/assert。但**源码按 README 执行
`idf.py build` 会在配置阶段失败**：`main/CMakeLists.txt:1` 的
`include(../app/sources.cmake)` 在 ESP-IDF 组件依赖扫描阶段相对项目根解析，指向仓库父目录，
找不到实际存在的 `app/sources.cmake`。改为
`include(${CMAKE_CURRENT_LIST_DIR}/../app/sources.cmake)` 后同一源码可完整构建出
`CellScope.bin`（949,488 B）。这是合入前需要修正的阻塞项。

HAT 18650C V1.1 的 INA226/AW32257 未在当前虚拟 profile 建模，电池监测、充电/OTG 控制、
电量计与健康度算法均只能停留在代码级核对。

## 关键证据

- 构建：PR head 干净 checkout 的 `idf.py build` 在 `CMakeLists` 配置阶段报
  `include could not find requested file: ../app/sources.cmake`；仅修复该 include 路径后构建成功，
  `project_version=V1.0.0`，`CellScope.bin` 949,488 B。
- 产物：作者 merged BIN 1,012,800 B，SHA-256
  `9bfb6d4621bdd29dd2d5f6d4da2c35351e13fc9803e3a6d1770b71dd0351fca3`，与 `firmware/SHA256SUMS` 一致。
- 虚拟设备：虚拟 StickS3 串口有 `CellScope ready`、`BMI270 ready`、`ES8311 DAC ready`；
  注入 A/B 按键走通语言 → 容量 → 操作说明 → 进入 Monitor → Trend；帧图 135×240，
  Monitor/Trend 因未建模 HAT I²C 器件显示 `I2C OFFLINE`。
- CI：Formatting Check 成功；ESP-IDF Build Check 因 runner 拉取 `espressif/idf:v5.5.4` 超时失败
  （基础设施原因，非编译结果）。

## 文件

- `report.md`：完整评审报告、代码位置与边界
- `run.json`：结构化记录
- `evidence/build-summary.md`：构建环境、失败日志与修复后构建结果
- `evidence/virtual-device-summary.md`：虚拟设备观察与限制
- `evidence/serial-excerpt.txt`：脱敏后的关键串口摘录
- `evidence/onboarding.png`、`evidence/monitor-i2c-offline.png`、`evidence/trend-i2c-offline.png`：虚拟设备帧图
- `patches/0001-cmake-include-path.patch`：建议的最小修复

## 未覆盖项

- `hardware validation`：NOT RUN。无 StickS3 + HAT 18650C V1.1 实机。
- HAT 电池/充电/OTG/电量计/健康度/校准/历史：NOT RUN。`sticks3` 虚拟 profile 未建模
  INA226 与 AW32257，画面显示 `I2C OFFLINE`。
- 姿态旋转与音频输出：NOT RUN（仅观察到 BMI270、ES8311 驱动初始化成功）。
- 预编译 BIN 与 PR 源码构建产物的逐字节一致性：未验证。
- 未关闭 PR、未修改或 push 上游仓库。
