# Tab5 USB Host MSC 接入 Device Service

- 日期 `2026-12-11`
- 结果 `PASS`，原生 Device Service 虚拟设备验证
- 工作类型 `code_change`
- 任务来源 `TAB5-01 / T2`
- 源码版本见 [run.json](run.json)
- 环境为 macOS arm64 隔离 Device Service、Tab5 自动档案及 GT911/ILI9881C 档案

Tab5 会话可以绑定原始只读磁盘镜像，通过 `usb-msc` 插拔虚拟 U 盘。
ESP-IDF 来宾从第 4 扇区读回 512 字节并报告拔盘。原版 Maker Fighter
另开会话完成 HID 回归。

## 关键证据

- 来宾输出 `MSC_ENUMERATED`、`MSC_READ_SECTOR_4_OK`、`MSC_REMOVED`。
- DWC2 记录 Bulk-Only Transport 命令、512 字节数据和 13 字节状态。
- 上传镜像的 LBA 4 与来宾返回字节完全相同。
- 取证 ZIP 在关停前请求。租约和虚拟 Flash 均已释放。
- 固件、二进制、ROM、镜像、帧和证据 ZIP 的哈希见 [虚拟设备摘要](evidence/session-summary.json)。

## 文件

- [完整报告](report.md)
- [结构化记录](run.json)
- [虚拟设备摘要](evidence/session-summary.json)

复现脚本随平台源码一并交付。补丁通过分仓提交提供。

## 未覆盖项

物理 USB、电气行为、浏览器来宾、原版应用的 MSC 文件系统、
USB device 模式与常驻部署均为 `NOT RUN`。
