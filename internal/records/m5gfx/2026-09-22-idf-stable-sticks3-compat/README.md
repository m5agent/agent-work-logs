# M5GFX × ESP-IDF 稳定版在 ESP32-S3（StickS3）上的构建兼容矩阵

- 日期：`2026-09-22`
- 结果：`PASS`（构建/链接层 + 实机运行层；屏幕内容判定为 `PARTIAL`，相机过曝）
- 工作类型：`report`
- 问题来源：内部任务（用户要求验证 StickS3 上“最新稳定版 IDF + M5GFX”是否有兼容问题）
- 源码版本：`m5stack/M5GFX @ 0.2.30`（tag，`git clone --branch 0.2.30`）与仓库内 `M5GFX 0.2.28`
  （`m5stack-uiflow-2.0-project-group/uiflow_micropython @ 44e3786b` 的 `m5stack/components/M5Unified/M5GFX`）
- 环境：Apple Silicon macOS + 内部 ESP-IDF 容器编译调度器（官方 `espressif/idf` 镜像，linux/arm64 原生）；
  目标 `esp32s3`

## 结论

用**官方 IDF 镜像**把 M5GFX 当作 ESP-IDF 组件，对 `esp32s3` 目标跑了 4 组构建，全部成功：

| 场景 | 结果 | 应用镜像大小 |
| --- | --- | --- |
| M5GFX 0.2.30 + IDF **v6.0.2**（当前最新稳定） | `succeeded` | 368,960 B |
| M5GFX 0.2.30 + IDF v5.5.5 | `succeeded` | 367,152 B |
| M5GFX 0.2.30 + IDF v5.4.4 | `succeeded` | 381,728 B |
| M5GFX 0.2.28（固件在用版本）+ IDF v6.0.2 | `succeeded` | 368,016 B |

M5GFX 0.2.30 在三个 IDF 版本上**零编译告警**；0.2.28 在 v6.0.2 上只有 1 条无害告警
（`common.cpp` 的 `get_rc_fast_frequency` set-but-not-used）外加一条 IDF 的 legacy-I2C 弃用提示。
源码层面 M5GFX 0.2.30 有 **62 处 `ESP_IDF_VERSION` 分支**，其中 SPI 面板总线、LEDC 背光、I2C
复位寄存器等 ESP32-S3 关键路径都显式包含 `>= IDF 6.0.0` 分支。

**实机运行**（第二轮追加）：把其中的 v6.0.2 产物烧进实体 StickS3 后
- 上游 `build_test` 场景：串口出现 `I (346) M5GFX: [Autodetect] board_M5StickS3`，板卡自动识别命中 StickS3；
- 最小场景：`M5GFX_INIT_OK=1 W=135 H=240`（面板几何正确）、`M5GFX_DRAW_DONE`，随后 38 s 内 38 次
  `M5GFX_TICK`、**0** 条 watchdog/panic；
- 相机：LCD 确已点亮（内容过曝，`PARTIAL`）；测试后已把测试前固件 `fw-00498fd00ff84da1` 原样刷回，
  节点回到 idle/可分配、Lease 已释放。

## 关键证据

- 构建或运行：4 次 `idf.py build`（内部容器调度器，官方镜像），全部 `succeeded`
- 产物或部署：未部署；应用镜像大小与 SHA-256 见 `evidence/build-matrix.md`
- 实机或服务执行：`NOT RUN`（未烧录、未上电运行）
- 日志、测量或协议：`evidence/compiler-diagnostics.txt`（逐场景编译告警）、
  `evidence/m5gfx-idf-version-guards.txt`（IDF 版本分支清单）、`evidence/runtime-task-summary.md`
  （实机任务/产物/标记）、`evidence/runtime-1-build-example-serial.txt`、`evidence/runtime-2-minimal-serial.txt`、
  `evidence/runtime-camera-*.jpg`、`evidence/restore-verification-serial.txt`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建矩阵、编译诊断、版本分支清单
- `patches/`：不适用
- `code/`：可重建的最小工程（`CMakeLists.txt`、`main/`、`sdkconfig.defaults`、`.esp-build.yml`）

## 未覆盖项

- 屏幕**内容**未硬判：治具相机对该小尺寸高亮 LCD 过曝，只能确认“屏已点亮并被驱动”（`PARTIAL`）。
- 未测 M5Unified（0.2.23）+ M5GFX 组合、Arduino-as-component 组合、其他芯片目标。
- 未测 IDF v6.x 的非 6.0 分支（如后续 6.1）。
- 上游 `build_test` 场景出现 1 次 task watchdog（该示例 `setup()` 长时间阻塞 CPU1 所致），
  已用最小场景（带 `vTaskDelay`）隔离复核为**示例行为、非兼容性问题**。
