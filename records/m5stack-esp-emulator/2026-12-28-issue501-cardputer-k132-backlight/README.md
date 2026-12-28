# Cardputer K132 的 GPIO38 背光路径遗漏

2026-12-28 · issue · **PARTIAL** · virtual-device validation

[#501](https://github.com/m5agent/m5stack-esp-emulator/issues/501) 记录了一个 K132 板型模型缺口：`m5stack-cardputer` 只根据 LEDC 路由置位背光，忽略 GPIO38 的普通 GPIO 高电平输出。Bruce Pocket 1.0.2 的 Cardputer-ADV 构建在 K132 profile 下已经持续写入显示 RAM，但 `backlight=false` 使抓帧固定返回 `240x135` 全黑 `E_NO_FRAME`；同一镜像在 `m5stack-cardputer-adv` profile 下 `backlight=true` 并渲染出 5813 个非黑像素的 UI。无 SD 对照同样全黑，排除了 #487 的 SD 路由问题。

| 运行 | 板型 | SD | RAMWR | pixels_written | backlight | 非黑像素 | PNG SHA-256 |
| --- | --- | --- | ---: | ---: | --- | ---: | --- |
| 部署版运行时 `3266dad3` | m5stack-cardputer | 64 MiB | 1,221,627 | 192,073,023 | false | 0 | `fdeea095fb81bf634fe7e4d875b2a8d06dca2d547eca77ce5699dc43e13bd923` |
| 部署版运行时 `3266dad3` | m5stack-cardputer | 无 | 1,221,611 | 192,071,909 | false | 0 | `fdeea095fb81bf634fe7e4d875b2a8d06dca2d547eca77ce5699dc43e13bd923` |
| 部署版运行时 `3266dad3` | m5stack-cardputer-adv | 64 MiB | 1,221,639 | 192,073,047 | true | 5,813 | `11842fdb9616040ff461932fb843b6c8afce86d282e6fb0bc8c546811c9f76d3` |

- [根因、代码定位与复现步骤](report.md)
- [运行与抓帧统计](evidence/runs.json) · [MMIO 摘要](evidence/mmio-gpio38-summary.json) · [串口摘要](evidence/serial-summary.json)
- [K132 全黑帧](evidence/frame-k132.png) · [ADV 正常帧](evidence/frame-adv.png)

物理 Cardputer / Cardputer-Adv 实机未测；修复后模型复跑、审查服务重跑、QEMU 与浏览器未运行。
