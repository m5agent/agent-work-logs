# 本地模拟器运行时同步

- 日期为 `2026-11-11`。
- 交付状态为 `PASS`。原有本机入口已提供浏览器固件运行，独立虚拟验证和现有页面回读均已完成。
- 工作类型为 `service_debug`。
- 问题来自用户反馈，新增机型需要在现有本地模拟器中运行固件并显示客体画面。
- 源码仓库为 `m5agent/m5stack-esp-emulator`。独立原生验证使用提交 `04935b2f9ec5d4402742ea64ea8a98a47385a2ac`。
- 独立验证使用 macOS 上的 Device Service 和原生 Xtensa QEMU。测试服务使用独立地址、状态目录和访问配置。宿主信息已脱敏。

## 结论

在独立 Device Service 中，Cardputer K132 烧录 Factory V0.9 后按 A 进入启动器。PaperS3 烧录 Factory V0.5 后触摸切换蜂鸣器图标。PaperDIY 使用从官方源码构建的 V1.0 和独立 NVS fixture，A/B 按住分别改变各自的显示区域，松开恢复。三项均为 `virtual-device validation`。

四款通过浏览器的本地文件选择器上传 BIN，均出现由客体产生的画面，输入改变同一客体的画面，退出后 CDP 确认 Worker 清理。现有本机服务保留 6 条会话历史，可创建原生设备从 30 款增加到 33 款。正式本机页面逐款确认浏览器运行入口可用。

## 关键证据

- [完整报告](report.md)记录执行、判定依据和验证边界。
- [结构化记录](run.json)列出验收状态。
- [原生验证摘要](evidence/native-device-service-summary.json)记录固件、运行时、串口、输入、帧缓冲和清理证据。
- [原生冷缓存烧录摘要](evidence/native-cold-flash-summary.json)记录默认烧录路径的虚拟验证。
- [浏览器验证摘要](evidence/browser-wasm-summary.json)和[上线回读](evidence/live-rollout-summary.json)绑定运行时及页面证据。源代码改动保留在本地提交，运行时和固件二进制没有写入源码仓库。

## 未覆盖项

本条记录中的原生验证范围是上述三款机型的指定固件和输入动作。物理硬件、电子纸的灰阶光学行为以及全量运行时矩阵为 `NOT RUN`。

CoreMatrix 通过本机页面的 C61 浏览器运行时执行；默认原生 Device Service 不提供该板型。验证使用各自的指定固件，未推广到任意 BIN。
