# Tab5 ISP 统计复审修订

- 日期 `2026-12-11`
- 工作类型 `code_change`
- 结果 `PASS`（virtual-device validation）
- 来源 [独立复核](../2026-12-11-independent-isp-review/report.md)
- 源码 [运行时 #69](https://github.com/m5agent/esp32sim/pull/69) `4857c1361cd48bc3a4abb4e94a3c8592b4b3172e` 和 [平台 #469](https://github.com/m5agent/m5stack-esp-emulator/pull/469) `fcd9080176d6dac0db497d2bd64912348867c6c4`
- 环境 macOS arm64、独立 Device Service、Tab5 auto、ESP-IDF v5.5.5

AWB 每次使能上升沿采集一次。AF 的锐化旁路统计取 gamma 后亮度，
夹具使用合法的 1024×1024 窗口。修订夹具、原版 Camera 和三个 Tab5
回归路径均通过。各会话均在停机前取得 ZIP，已核对成员摘要、租约和可变 Flash 的释放。

- [完整报告](report.md)
- [执行记录](run.json)
- [固件、运行时、逐帧及清场摘要](evidence/summary.json)

启用锐化后的 AF 数据面仍开放。实体设备、浏览器 Camera 来宾、JPEG
和长时采集为 `NOT RUN`。分支等待独立复审。
