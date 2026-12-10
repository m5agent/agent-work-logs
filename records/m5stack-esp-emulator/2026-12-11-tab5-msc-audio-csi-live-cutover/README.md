# Tab5 MSC / audio / CSI milestone: resident live cutover (2026-12-11)

把本机三个常驻 launchd 服务（Device Service `8787`、固件审核用 Device Service
`18853`、LAN 网关 `18787`/`8787`/`18788`）切换到平台 `main`
`f8419d1c2e0ee3df6df8d4ee6d514321b43c9692`（PR #455–#460，esp32sim `505246cf`），
回滚目标是上一个已验证发布 `b389de28…-native-20261211-c6reset-cdc-tab5`。

- 结论：候选实例 14 项检查全部 `PASS`，切换一次重试后 `APPLIED`，切换后只读复核 `PASS`。
- 关键新增能力（相对上一发布）：Tab5 USB host 只读存储、I2S0 扬声器捕获与 SDMMC 原生默认路由、
  SC2356 CSI 抓帧与相机注入、可选 DoH 解析器有序回退、C6 Wi-Fi/BLE 共存夹具、98TAB5 文档。
- 实机、射频、功耗、声学和浏览器/WASM 没有在本任务中执行，见 report 的 NOT RUN。

文件导航：

| 文件 | 内容 |
| --- | --- |
| `report.md` | 构建、候选验证、切换、复核、边界与回滚 |
| `run.json` | 机器可读记录（提交、运行时、检查、失败、NOT RUN） |
| `evidence/summary.json` | 有界证据摘要（检查状态、固件与站点哈希、实机复核结果） |

回滚：在发布目录执行 `sh rollback-command.txt`，脚本用 `backups/` 恢复三个启动器并重启。
