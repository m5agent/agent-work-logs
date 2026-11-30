# 冻结 QEMU 的跨站隔离重基验证

浏览器 WASM 虚拟设备验证。PR #277 重基于 `538ac6d099b806fa12f4908895cd62a7f71f23fd`。验证提交为 `423795b69290118c8d5d61ba75090160d56af7c8`，已合入 `fcc6761410b7622a48b46a0938160b5a05e95992`。冻结 QEMU 来源为 `40edccac415693c5130f91c01d84176ae6008566`，Xtensa WASM SHA-256 为 `8067a6b8d599f81bfe454da0318377fcb783c8ee4198fc69d3a042c1311d2c1e`。

混合 esp32sim 和冻结 QEMU 的本地导出使用 Chrome 156.0.8078.4。跨站父页无 SharedArrayBuffer，内页隔离后启动真实 QEMU 与 pthread Worker。CoreS3 和 Cardputer-ADV 各通过 31 项检查，包括固定组合固件启动、默认源码经串口执行、画面、编辑器操作和关闭前的 Worker 回收。CoreS3 固件 SHA-256 为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，Cardputer-ADV 为 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd`。

首次单独导出 QEMU 时，CoreS3 在首次编程就绪前触发一次 `LoadStorePIFAddrError`。混合导出在相同 QEMU 签名、固件与源码重新运行时通过。单独导出失败原因未定位。Python 平台回归执行 2,600 项，跳过 11 项。Node 合约、四项生成验证器、补丁范围和 PR CI 全部通过。

复验时使用 `platform/tools/build_public_site.py` 同时传入锁定 esp32sim、冻结 QEMU/C61 和 LittleFS 构建。在两个固定板型分别运行 `M5_PUBLIC_DOCS_EMBED=1 M5_UIFLOW_SMOKE_ONLY=1 node platform/tests/test_public_uiflow_guest.mjs`，设置 `M5_QEMU_DEVICE` 及导出目录。摘要保留原报告 SHA-256、板型、检查名称和结果，省略临时会话、端点与存储路径。混合导出与实体设备或 GitHub Pages 验证分开计数。

[检查摘要](run.summary.json) · [PR #277](https://github.com/m5agent/m5stack-esp-emulator/pull/277)
