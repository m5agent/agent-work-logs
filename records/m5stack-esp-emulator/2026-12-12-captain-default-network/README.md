# Chain Captain 原版 UIFlow2 默认联网

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation，Chain Captain 默认启动）；逐设备普查为目录及定向抽测
- 工作类型：`code_change`
- 问题来源：Device Service 工作台选择 Chain Captain 和默认 UIFlow2 后，设备显示 Wi-Fi Offline
- 源码版本：m5agent/m5stack-esp-emulator，基线 `8625f05da9f773eee2b310dafb075a540f759b0c`，候选 `4190028f7bf62f55cfef6af1c96c7dca88b7e82e`
- 环境：独立 Device Service，原生 esp32sim 与浏览器 esp32sim-WASM

同一 v2.5.5 官方镜像在基线工作台的「自动」模式使用浏览器 WASM，设备停在
Wi-Fi Offline 和 Service Offline。原生服务已经具备该镜像的配网和云端授权。
候选工作台的「自动」模式提交原版镜像，来宾完成 DHCP、DNS、SNTP 并显示 Service Online 和六位 Access Code。

- [完整报告与逐设备审计](report.md)
- [结构化执行信息](run.json)
- [运行时、固件、帧和证据 ZIP 哈希](evidence/summary.json)
- [PR #479 独立复核](followups/2026-12-12-pr479-independent-review/README.md)

物理硬件、UIFlow 账号绑定、云端代码执行及未抽测设备的新来宾运行均为 NOT RUN。

- [PR #479 服务失联修复与复验](followups/2026-12-12-pr479-service-fallback/README.md)
- [PR #479 服务失联修正版独立复核](followups/2026-12-12-pr479-fallback-independent-recheck/README.md)
- [PR #479 第三轮独立复核](followups/2026-12-12-pr479-third-independent-review/README.md)
- [PR #479 刷新恢复、上传和网关回退修复](followups/2026-12-12-pr479-reload-upload-gateway/README.md)
- [PR #479 原生会话释放与跨标签页恢复](followups/2026-12-12-pr479-lease-ownership/README.md)
- [PR #479 原生租约恢复的时钟边界](followups/2026-12-12-pr479-clock-recovery/README.md)
- [PR #479 由 Device Service 确认原生租约](followups/2026-12-12-pr479-service-authority/README.md)
- [PR #479 第五轮独立复核](followups/2026-12-12-pr479-fifth-independent-review/README.md)
- [PR #479 Device Service 状态目录独占锁](followups/2026-12-12-pr479-state-directory-lock/README.md)
- [PR #479 保留 Device Service 的状态与锁路径](followups/2026-12-12-pr479-worker-state-path/README.md)
- [PR #479 第八轮独立复核](followups/2026-12-12-pr479-eighth-independent-review/README.md)
- [PR #479 第七轮独立复核](followups/2026-12-12-pr479-seventh-independent-review/README.md)
- [PR #479 服务别名恢复与实例 ID 首次写入](followups/2026-12-12-pr479-alias-atomic-id/README.md)
- [PR #479 第六轮独立复核](followups/2026-12-12-pr479-sixth-independent-review/README.md)
