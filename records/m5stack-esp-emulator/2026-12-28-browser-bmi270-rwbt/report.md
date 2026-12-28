# 浏览器运行时更新与原版应用复测

## 原因和改动

原生运行时已包含两项修复。静态工作台独立固定在 esp32sim 的 e603ab27，仍缺少 BMI270 FIFO 与经典 ESP32 蓝牙启动改动。基于 [3a385323](https://github.com/m5agent/m5stack-esp-emulator/commit/3a385323e538674283a6379b46f5fbe41e65b6bb)，[四处来源声明](https://github.com/m5agent/m5stack-esp-emulator/commit/27b21beffa91a003b900f1945756ab876cbec2e6)一同更新到 [34bbe61f](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97)。保留所有校验、板型准入和原有 QEMU-WASM 资产。导出清单包含 2341 个资源，相比先前发布清单只有 [6 项](evidence/export-summary.json)摘要变化。

## 操作和观察

按仓库 docs/pages-deployment.md 准备固定运行时、文档 SD 和 TLS 构建产物，以 platform/tools/bootstrap_browser_runtime.py 构建 esp32sim，再用 platform/tools/build_public_site.py 导出。采用 `--base-path /m5stack-esp-emulator/` 和空 service URL，按[步骤](evidence/browser-summary.md)使用 Chrome 在两个独立上下文加载本地 BIN。两例用 SwiftShader 做功能观察，硬件渲染门禁单独计。WASM 为 `253a8c0b059c0e4baad5acd6724a59511f9616b91af088a6eddaf54ab08eee72`。

Atom Lite 串口依次出现 BLE、Bluetooth、Free heap 和 Commands，应用模拟发动机启动并转到怠速，绿色指示灯发生变化。StickS3 注入 A、B、B 并分别释放，振动页显示 0.08 mm/s RMS、0.003 g。49.4 秒来宾时间内没有无数据告警，另有六次 PHY 校准超时警告。两例各有一个运行中的 Worker，停止后均为零。保留[逐例摘要](evidence/browser-summary.json)，省略原日志、设备标识、设置页及固件本体。

## 范围与回退

仅验证所列固件与控制器行为。物理精度、射频、外部蓝牙对端均为 NOT RUN。两份原版 BIN 均由用户文件入口加载，公开站点不内置。回退时同步撤销四处来源变更并重新构建和校验，或恢复此前已经验证的静态包。

## 正式发布

[PR #500](https://github.com/m5agent/m5stack-esp-emulator/pull/500) 的四项推送和合并检查通过。主分支 [a99d0bc2](https://github.com/m5agent/m5stack-esp-emulator/commit/a99d0bc2371a51b483d5a019c5d6155773446d59) 与已验证的 PR 头提交文件树一致。因主分支进入正式构建，已取消先前分支上的预览构建。主分支 [CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/52222639563) 及 [Pages 工作流](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/52222661576) 成功。使用 public-site.yml，publish=true、reuse_verified_runtimes=false，路径为 `/m5stack-esp-emulator/`，未配置服务 URL。由 macOS 托管任务分别从源码编译两个 QEMU 目标，并运行站点验收、上传和部署。

### 两轮独立检查

- 本机候选包的[导出身份](evidence/browser-export.json)、[前置检查](evidence/browser-checks.json)和[完整报告](evidence/browser-aggregate.json)对应同一清单。两路并发用于功能检查。50 项阻断全部通过，72 项独立诊断中 71 项通过。PaperDIY 在硬件复位模拟后出现 Guru Meditation，异常类型没有完整记录。同一固件、运行时与脚本单独复测通过 64 项，复位前后 console epoch 由 0 变为 1，Worker 由 6 个降至 0。[保留两次结果](evidence/browser-paperdiy.json)。
- [托管工作流](evidence/hosted-checks-summary.json)串行执行 122 项，50 项阻断全部通过，72 项诊断中 71 项通过。StackChan 编辑器在多行循环检查后遇到 QMP qom-get timed out，清理后零 Worker。取线上发布清单、完整匹配全部文件字节，在本机隔离副本重跑同一 test_public_uiflow_guest.mjs，固件、ROM、WASM、clockDivisor 与原测试相同，64 项通过。复位时 console epoch 从 0 到 1，退出后 Worker 从 6 到 0。[报告保留两轮记录](evidence/stackchan-summary.json)。两次间歇性诊断失败的根因均未确定。

### 站点核对与来宾实测

下载并按 Actions 产物摘要校验[托管发布包](evidence/hosted-summary.json)，逐项检查 2,341 个文件的大小与 SHA-256。发布清单摘要为 `ea0f8183e882d8514d2ecf02f565e41f36328fe6b33ecd8d4eb91af37f3fa6bb`。相对本机候选包，另有 CoreMatrix C61 的 WASM 与运行时元数据两项不同。相对上次线上版本，合计 8 个文件变化。核对 [HTTPS 清单和资源](evidence/https-summary.json)，线上清单逐字节匹配，读回全部变化及 14 个额外文件，另核对首页。未对其余未变化资源逐一发送请求。

- 在[公开页面](https://m5agent.github.io/m5stack-esp-emulator/)用相同上传路径和按键重做两份原版 BIN。Atom Lite 启动并显示状态变化。StickS3 振动页显示 0.08 mm/s RMS、0.003 g，进入转速页，仍有六次独立 PHY 警告。两次停止后 Worker、iframe 都为零。[线上记录](evidence/live-browser-summary.json)。
- [Cardputer K132](evidence/https-k132-summary.json) 使用 test_public_cardputer_k132_keyboard_guest.mjs 和 esp32sim，从键盘和指针各触发 56 组按下与释放，观察到 K132_MATRIX_READY、K132_MATRIX 224 () 和 KeyboardInterrupt，Worker 归零。
- [CoreMatrix C61](evidence/https-c61-summary.json) 使用 test_public_qemu_corematrix_stock.mjs、线上 M5_PUBLIC_URL、M5_COREMATRIX_ENGINE=qemu-wasm 与 M5_COREMATRIX_FOLLOW_DEFAULT=0。原版 UIFlow2 v2.5.4 出现 CM_BOARD 152 16 16，216 字节 USB 输出、按键边沿、九个帧状态及 Quick Start 画面通过，5 个 Worker 降至零。

仅作 virtual-device validation。站点发布不携带来宾 BIN，未绑定云账号或使用物理设备。需要回退时可使用[上次已验收的站点归档](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261225-b5d79c7f)，复核摘要后重新部署。
