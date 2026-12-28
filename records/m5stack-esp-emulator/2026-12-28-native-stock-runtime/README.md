# 原生运行时升级与官方 UIFlow2 工作台回归

2026-12-28 · code_change · virtual-device validation · **PARTIAL**

在 macOS 上以 [esp32sim 34bbe61f](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97) 加原有串口补丁，复测 [原生修复](https://github.com/m5agent/m5stack-esp-emulator/pull/498) 和 [官方固件工作台](../2026-12-26-stock-console/README.md)。原生集成提交为 `e2d5e0d4c783dfc75d46540a72ea8d45b09076ae`。Chrome 交互使用独立 Device Service。

- **PASS**。Atom Lite 蓝牙启动和 StickS3 振动计读数通过。[应用复测](evidence/native-apps/README.md)给出原始输入、Flash、运行时、控制器响应和屏幕变化。
- **PASS**。40 款官方固件分别走原厂入口和原始 BIN 上传，另测一次 CoreS3 云启动。[逐板结果](evidence/uiflow.summary.json)及[同镜像跨板验证](evidence/bindings-summary.json)记录串口、MPY、联网和中断后的恢复。
- **FAIL**。两份旧应用 [#490](https://github.com/m5agent/m5stack-esp-emulator/issues/490)、[#495](https://github.com/m5agent/m5stack-esp-emulator/issues/495) 仍复位，升级 SDK 后的重建固件未测。云账号绑定、真实远程指令和物理硬件均为 NOT RUN。

[报告](report.md)、[结构化记录](run.json)、[浏览器操作](evidence/workbench-summary.json)、[验证脚本](code/UIFlow.md)及[测试记录](evidence/contracts-summary.json)可分层复核。复测使用已有固件和本地集成代码，本记录不分发固件或额外源码补丁。
