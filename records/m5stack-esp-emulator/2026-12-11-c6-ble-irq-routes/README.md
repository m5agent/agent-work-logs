# ESP32-C6 BLE 中断路由与 RFPLL 电荷泵

- 日期 `2026-12-11`
- 结果 `PARTIAL`
- 工作类型 `code_change`
- 任务来源 [RUNTIME-11 与 MeshCore 历史问题 #415](https://github.com/m5agent/m5stack-esp-emulator/issues/415)
- 环境 arm64 macOS 上的 esp32sim 原生 CLI 和隔离 Device Service
- 源码、固件、ROM 和执行产物身份见 [run.json](run.json)

完整 BLE 模型下，原版 coex 的 RFPLL 电荷泵首次轮询完成，后续 4 次 ICMP
应答和 ATT `00` 通过。固定 NanoC6、原版 MeshCore、官方 Tab5 sidecar
和共存夹具的源 5/6/9/10 只被清零。这些源保持 `OPEN`，下一步需要能
配置相应源的原控制器或厂商样本。

[报告](report.md) · [虚拟设备和基准摘要](evidence/summary.json)

真机、物理 RF、浏览器 BLE guest，以及四个待查源的正向投递和屏蔽对照
均为 `NOT RUN`。

[平台重排后的复跑和门禁](followups/2026-12-11-platform-rebase/README.md) · [独立复审](followups/2026-12-11-independent-review/README.md)
