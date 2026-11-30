# Tab5 输入恢复和完整候选回归

2026-11-30 · virtual-device validation

从公开固件归档逐项校验 Arduino docs 合并镜像。原版 UIFlow2 v2.5.3、
v2.5.4 和 Maker Fighter 1.4 从官方 CDN 获取并在运行前比对完整 SHA-256。
原 runner 直接读取原始合并镜像，Stock UIFlow2 输入保持原下载长度。
C6 采用 ESP-Hosted 2.0.13 的 ESP-IDF v5.4.2 构建，四段镜像和 ELF
均与 WLAN 里程碑清单一致。恢复后的固件和探针是实目录，并修复了独立套件入口。
[固件归档](https://github.com/m5agent/m5stack-firmware-archive) ·
[C6 里程碑清单](https://github.com/m5agent/agent-work-logs/blob/b2c5b12a4d45e63069a6d15e6393b0c60f72e1b6/records/esp32sim/2026-11-26-tab5-milestone-3/run.json)

候选实现 `696222b7062e51db6d4a8c119ffe2f698c40d0d8`。
同一 P4 release 可执行文件完成 35 个虚拟来宾运行，原检查器得到
**25 PASS / 1 DOCS-DEFECT / 2 NOT RUN**。原 Speaker 文档含 `##include`，
修正例程的五个频率和麦克风录放通过了实际 PCM 检查。RS485 和 UIFlow2
文档条目缺少可直接运行的示例，保留 NOT RUN。
[固件、运行物、ROM、35 次帧和串口回执](evidence/tab5-restored-matrix.summary.json)

第一次运行因宿主 150 秒墙钟上限中止在 2.998 秒虚拟时间。
重试提升常规和长唤醒墙钟上限，保留原虚拟时长和验收标准。
USB MSC SDK 第一次使用 Arduino-ESP32 3.3.13 构建，在主机 READY 后
未完成枚举。使用相同源码的 M5Stack Arduino 3.2.5 构建重跑，同一四秒
虚拟窗口中，来宾枚举设备并读取扇区 4，控制器记录了 BOT 的 CBW、数据和 CSW。
第一次失败也保留在回执。

`tools/tab5/` 收录源脚本、探针、输入生成和归档校验，提交为
`7fd98fff77067260c047afe845486c8b40ab5b50`，其相对运行时提交的变更只位于
该工具目录。便携入口单独跑通生成 SD 的来宾读写并渲染完整像素；
工具的探针构建和原 Speaker 编译失败也做了独立验证。完整矩阵使用恢复的
原 runner。主库配套接口由 PR #304 合入。
[便携套件](https://github.com/m5agent/esp32sim/tree/7fd98fff77067260c047afe845486c8b40ab5b50/tools/tab5) ·
[配套接口 PR #304](https://github.com/m5agent/m5stack-esp-emulator/pull/304)
