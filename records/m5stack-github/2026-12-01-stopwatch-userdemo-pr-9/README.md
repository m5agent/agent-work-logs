# M5StopWatch-UserDemo PR #9 MCUI migration review

- 日期：`2026-12-01`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5StopWatch-UserDemo/pull/9
- 源码版本：`m5stack/M5StopWatch-UserDemo @ e7d18cfd2a66380d7374a2caae0152b94e2b7dd1`（base `81099c7`）
- 环境：macOS arm64 构建主机；ESP-IDF v5.5.5；本机 Device Service 的 `stopwatch` profile（esp32sim，CO5300 466×466，CST820 触摸模型）；无实机

## 结论

PR #9 在 ESP-IDF v5.5.5 下构建通过，并在虚拟 C152（CO5300 466×466、CST820）上完成启动、首启引导、Launcher 顺序、设置页、Wi-Fi 页、秒表、表盘旋转与 FluidBox 动画的运行时验证。Launcher 共 9 个应用，FluidBox 位于最后，与 PR 描述一致；固件版本显示 V1.0。唯一需要合并前处理的是 CI `Formatting Check` 在该 head 上失败，本地用 clang-format 22.1.8 复现为 137 个受检文件里 70 个不符合 `.clang-format`。

证据等级为 **virtual-device validation**。C152-V11 的 CST9217 识别与多点触摸测试页没有对应虚拟模型，实机、音频、Wi-Fi 关联、电池与 PMIC LED 的亮度联动均未验证。

## 关键证据

- 构建或运行：`idf.py -DIDF_TARGET=esp32s3 build` 成功；app 3,514,896 B / 5,177,344 B 分区（32% 空余）；merged 镜像 `f52b2629…`，Device Service 归一化固件 `d854be2e…`
- 产物或部署：`evidence/build-pr9.md`、`evidence/runtime-identity.json`
- 实机或服务执行：虚拟设备会话（session 记录在 `run.json`），冷启动无 panic / 无 WDT；CST820 识别、boot logo 7 ms、A+B 长按回家、9 页 Launcher、Settings→Wi-Fi、Stopwatch 计时、IMU 旋转表盘、FluidBox 连帧变化
- 日志、测量或协议：`evidence/serial-session.log`、`evidence/serial-markers.txt`、`evidence/crash-summary.json`、`evidence/frames/`
- CI：`evidence/format-check.md`、`evidence/format-failing-files.txt`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建摘要、串口日志、崩溃摘要、运行时身份、11 张帧图、CI 格式检查复现
- `patches/`：不适用（只读评审，无本地改动）
- `code/`：不适用（复现使用上游 tag 与 `fetch_repos.py`）

## 未覆盖项

- 实机 C152 / C152-V11 的启动、显示、触摸与功耗：本机无设备。
- CST9217 识别路径与 V11 多点触摸测试页：虚拟 StopWatch 只建模 CST820（I²C 0x15），`supportsMultiTouch()` 在该模型上为 false，Diagnostics 分组按设计隐藏。
- 音频实际出声、Wi-Fi 关联/联网、电池与充电、PMIC LED 在亮度 0 时的点亮联动。
- FluidBox 长时间帧率与内存稳定性。
- CI 的 `Formatting Check` 失败是明确问题，不作为未覆盖项。
