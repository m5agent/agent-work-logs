# 可贴到 GitHub 的关闭草稿

## #294

已在 StackChan 的 Device Service esp32sim 会话复跑原版 BianLian 1.0.0。源镜像和组合后 Flash 的 SHA-256 均为 0226b61a637caa3b8a6efe6cfcfb9c582e254d25358cf14a85d62a18164657ee，esp32sim 提交为 c725503807a458cb817bfe980c787e9f6b15fa3d，原生可执行文件 SHA-256 为 28f14573ffdc7454b074b4cba3ba9b72b524907c81c0769c91a7c290f4a5fde3。

65.379 秒内采样 14 次。5.441 秒取得 320×240 非黑画面，其余 13 次非黑采样的 RGB 哈希各不相同。同 SHA 独立补测记录到面板 332 次 RAMWR、25,492,800 个像素和 376 次舵机读、611 次写，两轴角度随动画变化。会话取证后正常停止。原 issue 中「应用在跑、60 秒持续黑帧」的现象在这个后端未复现，建议关闭。

本次为 **virtual-device validation**。真机屏幕、电气及机械行为未测。

[同镜像复测证据](https://github.com/m5agent/agent-work-logs/blob/5bfc4606fab896e38e18cb5c56a7d383ab8316c2/records/m5stack-esp-emulator/2026-11-30-esp32sim-open-issue-triage/evidence/294-bianlian.summary.json)

## #268

使用原始 Cardputer-ADV Arduino Button 合并固件完成复测，固件 SHA-256 为 `07ebcecd82c9a64aad457f5e30eac140bfd24db8006506ea6f04489a860dc0e7`，补齐后的 8 MiB Flash SHA-256 为 `54ee755a50f4187e9ddfc96efb7ea996c896e46d4b99e2945ceb3183a1aa6f50`。esp32sim 提交为 `c725503807a458cb817bfe980c787e9f6b15fa3d`，浏览器 WASM SHA-256 为 `d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42`。

浏览器独立创建五次来宾，每次通过工作台 F12 实际向 GPIO0 送入按下和松开，串口均收到 `Button A Pressed` 与 `Button A Released`。五次均未复现 `ipc1` 栈观察点、仅停在 ROM 或 Worker 错误，Stop 后执行 Worker 均回收。独立 Device Service 会话使用同一原始 BIN，同样从 USB Serial/JTAG 收到两个边沿报文，取证后会话正常停止。

以上为 virtual-device validation（浏览器 WASM 及本地 Device Service）。真机和长期稳定性未测。建议按 esp32sim 路径关闭此条，同时保留历史 QEMU-WASM 失败证据。

[同镜像复测证据](https://github.com/m5agent/agent-work-logs/blob/5bfc4606fab896e38e18cb5c56a7d383ab8316c2/records/m5stack-esp-emulator/2026-11-30-esp32sim-open-issue-triage/evidence/browser-268.summary.json)
