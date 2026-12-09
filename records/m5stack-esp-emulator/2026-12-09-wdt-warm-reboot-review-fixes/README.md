# esp32sim WDT warm reboot 复审修复

- 日期 `2026-12-09`
- 结果 `PASS`，virtual-device validation
- 工作类型 `code_change`
- 评审 [esp32sim #50](https://github.com/m5agent/esp32sim/pull/50)、[平台 #443](https://github.com/m5agent/m5stack-esp-emulator/pull/443)
- 源码版本 `e75673f2098d4486bbf798d907e68fed179bdb54`，平台 `2e09a2478227e855d26ce961bbb8ff180f4d294d`
- 环境 Apple arm64、本地 ESP-IDF v5.5.5、隔离 Device Service

Core2 定向探针观测到 PRO 继续运行，APP 报告 `0x0b`。四板的 56 次复位、
构建和性能数据见[完整报告](report.md)。[机器摘要](evidence/replay-summary.json)记录固件、ROM、
串口和运行时哈希及七轮计时。[执行索引](run.json)

真机、浏览器和原厂菜单 TWDT 未执行。
