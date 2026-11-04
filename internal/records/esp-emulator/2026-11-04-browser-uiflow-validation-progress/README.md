# ESP Emulator 浏览器 UIFlow 验证进展检查点

- 日期：`2026-11-04`
- 结果：`PARTIAL`，完整任务仍在执行。
- 工作类型：`code_change / report / virtual-device validation`
- 问题来源：用户要求全部19款浏览器可运行设备的启动、默认UIFlow网页编程和完整输入验证；其余型号明确边界。
- 源码版本：本地检查点 `70ebf56ea186cae65666c34ae133cdcf270fb03b`，未推送源码分支；各次实际测试源 SHA 单独保留。
- 环境：Apple M4、Chrome/Metal ANGLE、Emscripten3.1.50 源码构建 browser QEMU；非物理设备。

## 结论

fresh75 构建、两款 classic 原始 Flash 冷启动功能、首四板工作台与按钮、StackChan 三区、Cardputer56键，以及修正观测后的 StopWatch 编辑器/配置模式按钮已有实测证据。Matrix 的一次同页 warm 组反而更慢。完整60项矩阵仍 ACTIVE/PARTIAL；此检查点不授全19款或线上验收。

## 关键证据

- 构建或运行：75层源码构建，WASM `96ea9f…ca1`；编译对象全部重建，功能结论来自独立 guest。
- 产物或部署：本地 V1/V2 导出分开绑定；未创建PR、未推送源码或部署。
- 实机或服务执行：均为 browser virtual-device validation，不含物理硬件。首四板为 Atom Matrix、StickC Plus、Cardputer-ADV、CoreS3。
- 日志、测量或协议：Body35/35；Cardputer516/516、112次输入；StopWatch 首帧FAIL→编辑器55PASS，默认PWR250ms FAIL→四个诊断→显式PM1应用模式19PASS。

## 文件

- [report.md](report.md)：执行范围、首次失败、修复和剩余工作。
- [run.json](run.json)：分层状态及复现入口。
- [evidence/validation-summary.json](evidence/validation-summary.json)：54KiB以内的脱敏派生证据、源/固件/运行时及原始文件 SHA/字节数；不是 raw。
- `patches/`、`code/`：不适用。源码分支仍为未完整验收的本地实现，本检查点不复制补丁或可变代码。

## 未覆盖项

委派时冻结集合之外14板的工作台/输入、此轮旧fixed20、另外三组warm、完整60的终态、PR、源码推送、部署、线上及物理硬件均未完成。活动矩阵后续结果需要独立 follow-up，不能倒填本记录。
