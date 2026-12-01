# #343 Cardputer-ADV / StackChan 启动 WDT 复验

## 结论

【虚拟设备验证】六个 Cardputer-ADV 原合并镜像走原生 esp32sim `review-sta`，StackChan Harmonica Coach 原镜像走原生 esp32sim 离线。七个会话均运行超过 60 秒，串口均未见 Interrupt WDT 或二次 core dump。

历史审查会话显式传了 `qemu-wifi` / `qemu`，覆盖了设备默认值。现有审查服务提交 `65b2c60feb70d2a90eb88820da67d4530f009f20` 已对具备能力的设备优先选用 esp32sim，把 `review-sta` 配置传给 Device Service，并保留受限回退。固定快照上的 review-sta 选择器测试 27 项通过。此次针对 esp32sim 的复验无额外 fork 修改或 host PR。[原问题](https://github.com/m5agent/m5stack-esp-emulator/issues/343) · [审查端原镜像复跑](https://github.com/m5agent/m5stack-esp-emulator/issues/343#issuecomment-7302847926)

## 精确执行身份

- Device Service 主线提交 `5980404495e86d6a4b1d2786cc31542f701e8ff2`，即 [#347](https://github.com/m5agent/m5stack-esp-emulator/pull/347) 合入版本。
- esp32sim fork `30539bf1a48bb1406716517ec763de9928da6fc1`，服务发布叠加层及实际二进制哈希见[运行摘要](evidence/runtime-comparison-summary.json)。
- 原审查件与实际启动的合并镜像分别校验 SHA-256。上传回读和会话固件 SHA-256 一致。两个散列、各会话串口和证据包散列均见[运行摘要](evidence/runtime-comparison-summary.json)。

## 原生复验

| 原始固件 | Device Service runtime / profile | 观察时间（秒） | WDT / dump reentry | 最大非黑像素 |
| --- | --- | ---: | --- | ---: |
| Geoputer 0.2.0 | esp32sim / review-sta | 60.6 | 0 / 0 | 2309 |
| 空中飞鼠翻页笔 1.0.0 | esp32sim / review-sta | 60.6 | 0 / 0 | 32134 |
| META RADAR 1.0.22 | esp32sim / review-sta | 60.5 | 0 / 0 | 32400 |
| META RADAR 1.0.23 A | esp32sim / review-sta | 60.5 | 0 / 0 | 32400 |
| META RADAR 1.0.23 B | esp32sim / review-sta | 60.5 | 0 / 0 | 32400 |
| Adversary 0.12.0 | esp32sim / review-sta | 60.6 | 0 / 0 | 3208 |
| Harmonica Coach | esp32sim / offline | 68.7 | 0 / 0 | 0 |

表中的 guest 串行启动，无输入注入。review-sta 使用原审查的 fixture-only 隔离、64 MiB 空白 FAT32 卡和 saved-station 预置。会话到达 running 后，每约四秒读取增量串口与新帧。另核对了 6 条存档中已实际路由到 esp32sim 且合并件散列匹配的 reviewer 会话。有关联网导航与 DHCP 结果见[运行摘要](evidence/runtime-comparison-summary.json)。DHCP 字段记录观察窗口末次状态。关闭前导出串口与证据 ZIP，并逐项校验 manifest 哈希。停止保留会话历史。

## Legacy 对照与边界

| 固件 | runtime / profile | 观察时间（秒） | IRQ WDT / dump reentry | WDT 首次观察（秒） |
| --- | --- | ---: | --- | ---: |
| Geoputer 0.2.0 | qemu / offline（初次探查） | 60.2 | 0 / 0 | — |
| Geoputer 0.2.0 | qemu / offline（同一 SD 卡） | 60.2 | 0 / 0 | — |
| Geoputer 0.2.0 | qemu-wifi / review-sta（初次探查） | 60.2 | 0 / 0 | — |
| Geoputer 0.2.0 | qemu-wifi / review-sta（原预置） | 60.3 | 0 / 0 | — |
| Geoputer 0.2.0 | qemu-wifi / review-sta（原预置＋审查联网导航） | 62.9 | 0 / 0 | — |
| Harmonica Coach | qemu / offline（原离线配置） | 68.3 | 0 / 0 | — |
| META RADAR 1.0.22 | qemu / offline（同一 SD 卡） | 60.3 | 0 / 0 | — |
| META RADAR 1.0.22 | qemu-wifi / review-sta（原预置） | 60.3 | 0 / 0 | — |

七个历史原会话的崩溃诊断都记录了 interrupt watchdog。五个历史控制台还保留触发行。PC 和 PS 来自原会话的 panic register dump。当前 QEMU 样本在可采样时记录了两个核心的即时 PC。带追踪的对照会话未取得 S3 IWDT stage-0 记录。具体 legacy 触发根因仍待原路径的中断时序证据。

Geoputer 的审查联网导航在 `esp32sim` 观察 60.4 秒，Interrupt WDT / dump reentry 为 0 / 0。 Geoputer 的审查联网导航在 `qemu-wifi` 观察 62.9 秒，Interrupt WDT / dump reentry 为 0 / 0。

Harmonica Coach 在 esp32sim 全程为黑帧，属于独立显示缺口。全应用交互、完整网络数据面、浏览器 WASM 和实体硬件本次均为 NOT RUN。审查提交关闭。公开摘要以散列和数字描述原始证据。
