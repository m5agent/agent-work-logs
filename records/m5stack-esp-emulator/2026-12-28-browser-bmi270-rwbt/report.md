# 浏览器运行时更新与原版应用复测

## 原因和改动

原生运行时已包含两项修复。静态工作台独立固定在 esp32sim 的 e603ab27，仍缺少 BMI270 FIFO 与经典 ESP32 蓝牙启动改动。基于 [3a385323](https://github.com/m5agent/m5stack-esp-emulator/commit/3a385323e538674283a6379b46f5fbe41e65b6bb)，[四处来源声明](https://github.com/m5agent/m5stack-esp-emulator/commit/27b21beffa91a003b900f1945756ab876cbec2e6)一同更新到 [34bbe61f](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97)。保留所有校验、板型准入和原有 QEMU-WASM 资产。导出清单包含 2341 个资源，相比先前发布清单只有 [6 项](evidence/export-summary.json)摘要变化。

## 操作和观察

按仓库 docs/pages-deployment.md 准备固定运行时、文档 SD 和 TLS 构建产物，以 platform/tools/bootstrap_browser_runtime.py 构建 esp32sim，再用 platform/tools/build_public_site.py 导出。采用 `--base-path /m5stack-esp-emulator/` 和空 service URL，按[步骤](evidence/browser-summary.md)使用 Chrome 在两个独立上下文加载本地 BIN。两例用 SwiftShader 做功能观察，硬件渲染门禁单独计。WASM 为 `253a8c0b059c0e4baad5acd6724a59511f9616b91af088a6eddaf54ab08eee72`。

Atom Lite 串口依次出现 BLE、Bluetooth、Free heap 和 Commands，应用模拟发动机启动并转到怠速，绿色指示灯发生变化。StickS3 注入 A、B、B 并分别释放，振动页显示 0.08 mm/s RMS、0.003 g。49.4 秒来宾时间内没有无数据告警，另有六次 PHY 校准超时警告。两例各有一个运行中的 Worker，停止后均为零。保留[逐例摘要](evidence/browser-summary.json)，省略原日志、设备标识、设置页及固件本体。

## 范围与回退

仅验证所列固件与控制器行为。物理精度、射频、外部蓝牙对端均为 NOT RUN。两份原版 BIN 均由用户文件入口加载，公开站点不内置。回退时同步撤销四处来源变更并重新构建和校验，或恢复此前已经验证的静态包。
