# m5stack/M5HAL #6 v2 API 更新评审

- 日期：`2026-12-29`
- 结果：`PARTIAL`（virtual-device validation + host-level test + build + code-level verification；`hardware validation` NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5HAL/pull/6>（作者 ainyan03，OPEN，无既有评论）
- 源码版本：PR head `1469663a5dac43d2b3322db71f66971ac9b3debe`，base `v2 @ f48949bd44d7e28011f67908df618849dd3b55be`；325 个文件，+43,557 / -3,327
- 环境：macOS arm64 host（Apple clang 21.0.0、PlatformIO native）、ESP-IDF 6.1、M5Utility main `1a910036`；Device Service `cores3`（esp32sim）虚拟设备

## 结论

未发现阻塞性功能缺陷。核心同步文件（`src/lhal`、`impl/lhal`、`src/lhal_if`）与 LovyanHAL `develop` `67357f2` 逐字节一致（322/322），
14 个固定 ABI 哈希匹配；本机 ESP-IDF 6.1 的 esp32s3 组件构建与最小 CoreS3 probe 固件均构建通过，虚拟 CoreS3 上
`AutoBoard` 检测到 CoreS3 并完成显示填充与背光控制（首帧 320x240 非黑）。框架 fake 测试 613/613 通过，所有静态契约检查通过。
PR CI 最终 45 项检查全部通过。

需要在评审中说明的一项主机测试观察：本机 macOS 上 `test_mux_remote` 新增的
`StreamRxDeadline.Unmonitored` / `.Monitored` 两个用例稳定失败（TIMEOUT_ERROR）；临时插桩确认是测试里
`sleep_for(65ms)` 在本机实际睡了约 104ms，超过请求的 100ms admission，首轮 peer poll 前即被服务端判超时。
同一用例在 PR CI 的 Linux 上通过，属于依赖主机睡眠精度的时序敏感测试，建议给测试留更多 admission 余量或在评审中确认宿主差异。

## 关键证据

- 虚拟设备：ESP-IDF 6.1 最小 probe 导入核心 `cores3` 配置，串口打印 `M5HAL_PROBE_BEGIN status=1 name=M5Stack CoreS3 board=10 panel=1 touch=2 err=` 与 `M5HAL_PROBE_DRAW clear=0 rect=0 backlight=0 display=1 backlight_count=1`；`frame.png` 320x240 非黑。
- 主机测试：`test_native` + `test_native_ndebug` 2311 用例（2307 通过、2 失败、1 skipped）；框架 fake 15 环境 613/613 通过。
- 构建：本机 ESP-IDF 6.1 esp32s3 `test/idf_component_build` PASS；probe 固件构建 PASS。
- 上游同步：322/322 文件一致，14/14 ABI 哈希一致，manifest SHA 等于 LovyanHAL `develop` 当前 head。
- PR CI（最终）：45/45 checks pass。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/`：测试/构建/CI/虚拟设备证据（本地绝对路径已脱敏）
- `code/fw-probe/`：可重建的 CoreS3 最小 probe 固件工程

## 未覆盖项

- `hardware validation`：NOT RUN；未使用实机，作者报告的 CoreS3/StopWatch 实机结果未复验。
- 虚拟设备仅覆盖 CoreS3 的 `AutoBoard` 探测、ILI9342 默认面板显示填充与背光；触摸只确认 Ready，未注入触摸事件；
  其他板卡（Core2/Tough/StopWatch/CoreP4X）、ILI9342E 探测、CST9217、Dual/Quad SPI、流式显示、blitter、UART/remote 运行时均 NOT RUN。
- 未逐行审阅全部 4.3 万新增行；重点核查 55 个非测试/非同步文件、同步清单与 ABI、构建与 CI 配置。
- PR CI 45 项检查全部通过；未在 PR 上发布额外审批（仅评审回复）。
