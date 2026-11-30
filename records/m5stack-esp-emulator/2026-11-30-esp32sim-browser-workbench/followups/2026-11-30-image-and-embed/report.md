# CoreS3 官方图片与冻结 QEMU 跨站回归

- 浏览器 WASM 虚拟设备验证。CoreS3 固定组合固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，esp32sim fork `c2329ebeb1f0a258eedecbab0dac7390aa31987f`，WASM `e9c99a3addf8f57a9c62ed59a89fba932061e1a272ac267c5bebf62101b6991d`，工作台候选 `64fb56755ea5ad06227c6c9391472a5efa315e8c`。
- 在两次独立来宾预先删除例程所需资源，再用原始 Display 绘图及 M5UI Image 源码从工作台运行。三次固定官方 URL 返回 HTTP 200，串口记录三个来宾 LittleFS 摘要。两次均有真实 RGB565 帧变化及编辑器 Interrupt 确认，Stop 后各回收其 Worker。[图片摘要](images.summary.json)
- 原始 Speaker 另一次独立复跑点击来宾屏幕中央 Play。导入校验通过，点击后观测窗口至少新增 25,485 个非零 WebAudio PCM 样本和真实来宾帧。同一来宾完成中断及 Stop，Worker 从 1 到 0。[点击摘要](speaker-touch.summary.json)
- 冻结 QEMU 隔离 PR 重基于 `1741c2a27b09f3427d60090247ef9f83800b716f`，PR head `b7d8dfb8e83e39933680a0018697d80f16fe62f1`。CoreS3 与 Cardputer-ADV 在跨站父页面内各通过 31 项烟测。父页面无隔离与 SharedArrayBuffer，工作台内页启用真实 pthread Worker。两个来宾均执行串口 MicroPython，并证实正常退出及 Worker 回收。[来宾摘要](qemu.summary.json) · [Service Worker 测试](coi.summary.json)
- 本轮使用本地静态导出和 Chromium。GitHub Pages 与实体硬件验证暂未运行。

## 复验

从固定候选版本运行 `platform/tools/build_public_site.py`，传入锁定 esp32sim 或冻结 QEMU/LittleFS 构建。图片验证以串口 REPL 删除对应 `/flash/res/img/` 文件，再运行摘要匹配的原始源码。保存实际网络状态、串口摘要、帧摘要和 Worker 关闭事件。冻结 QEMU 使用 `M5_PUBLIC_DOCS_EMBED=1 M5_UIFLOW_SMOKE_ONLY=1` 调用 `platform/tests/test_public_uiflow_guest.mjs`，分别配置 `M5_QEMU_DEVICE=cores3` 和 `M5_QEMU_DEVICE=cardputer-adv`。
