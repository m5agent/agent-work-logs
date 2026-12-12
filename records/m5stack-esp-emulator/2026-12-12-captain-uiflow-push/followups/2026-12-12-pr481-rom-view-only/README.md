# PR #481 Chain Captain 网页 ROM 显示去重

- 日期为 2026-12-12（UTC+08:00），结果为 PASS（virtual-device validation 与网页渲染合同）。
- 工作类型为代码修复与回归验证。[平台 PR #481](https://github.com/m5agent/m5stack-esp-emulator/pull/481)。
- 平台提交为 `c2d35bf6a5870af36364194a53472e96bb3da9a7`，直接基于 `59b0b295c3653f4bb80616c2d9a4e08035944f1c`。此前待审 head 为 `cc0a390369bad994ff592063e840716525a88ec4`。
- 环境为 macOS ARM64、独立原生 Device Service、Chain Captain 和 Core2 设备模型、Node 22.23.5 与 Python 3.13.15。

在同一来宾的 ROM 输出中，运行时先发 USB Serial/JTAG 数据，再发 UART0 数据。服务原样交付两份数据；只有网页默认串口过滤已确认的重复 ROM 行。实际官方固件会话的默认网页视图显示一条启动 banner，保留六位 Access Code；重启会话中每次启动一条。原始串口、逐块分页、分路 USB、`/wait` 和 `/crash` 均保留 main 行为。

- [复现与方式选择](report.md)
- [同会话脱敏摘要](evidence/rom-view.summary.json)
- [运行记录及测试](run.json)
- [网页视图回放](code/verify-views.mjs)

NOT RUN 包括物理硬件、交互浏览器、浏览器来宾、CoreS3 USB CDC、真实账号云下发、合并和部署。摘要省略会话标识、地址、接入码及原始载荷。
