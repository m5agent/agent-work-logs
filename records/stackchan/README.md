# StackChan 记录

| 日期 | 主题 | 结果 | 记录 |
| --- | --- | --- | --- |
| 2027-01-02 | Issue #153：3D 模型许可与 `app/` 缺失许可文件 | `REVIEW`（code-level verification：`app/` 与仓库根无 LICENSE/THIRD_PARTY_NOTICES，GLB 无许可元数据，模型条款需维护者确认；硬件/虚拟设备 `NOT RUN`） | [查看](2027-01-02-issue-153-model-license/) |
| 2026-12-30 | Issue #151 后续：测试固件安装/恢复与数据保留 | `REVIEW`（code-level verification：OTA/仅 app 分区更新保留 NVS/assets；云端 agent 数据保留需避免 unbind/factory reset；无测试固件与内部排期信息；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-30-issue-151-data-preservation-followup/) |
| 2026-12-30 | Issue #151：电池冷启动点屏即灭 | `REVIEW`（code-level verification：Aw9523 先写 P1_7 BOOST_EN 再配方向导致升压突入；main/v1.6.2 均未含软启动；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-30-issue-151-battery-cold-boot/) |
| 2026-12-21 | Issue #150：第二次唤醒在 idle 被静默丢弃 | `REVIEW`（code-level verification：第三方 stackchan-mcp v1.18.0/xiaozhi v2.2.6 跳过 connecting；官方 v1.6.2 已含 v2.5.2 修复；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-21-issue-150-wake-word-idle/) |
| 2026-12-19 | PR #149：可选设备端音乐感应跳舞 | `PARTIAL`（首轮列出冲突/暂停/flash 等问题；follow-up `a4a5588` 验证重基、暂停接线、自检音乐 255/256、flash 实测 197.5 KiB，仍发现 mic tap 立体声交错与 lock 未提交；真机与完整闭环 `NOT RUN`） | [查看](2026-12-19-pr-149-song-reactive-dance/) |
| 2026-12-17 | Issue #146：舞蹈期间 USB 串口消失但整机不复位 | `REVIEW`（code-level verification：新症状为仅 USB 链路丢失；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-17-issue-146-usb-link-loss/) |
| 2026-12-12 | Issue #148：v1.6.2 后 Wi-Fi 报 driver reason 17 | `REVIEW`（code-level verification：IDF 6.1 WPA3-compatible/RSN-override 默认开启；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-12-issue-148-wifi-reason-17/) |
| 2026-12-11 | PR #147：CoreS3 麦克风读取失败上报 | `PASS`（virtual-device validation + host-level test；物理硬件 `NOT RUN`） | [查看](2026-12-11-pr-147-mic-read/) |
| 2026-12-07 | PR #145：AI.AGENT 语音解码与 AFE fetch 任务绑核 | `REVIEW`（code-level verification；补丁可应用到 v2.5.2，IDF 6.1 FPU 机制与 API 契约核对通过；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-07-pr-145-audio-core-pinning/) |
| 2026-12-06 | Issue #144：v1.6.2 英文按日语发音 | `REVIEW`（code-level verification；硬件/虚拟设备 `NOT RUN`） | [查看](2026-12-06-issue-144-japanese-english-pronunciation/) |
| 2026-10-29 | 开机自动跳舞固件（表情、12 灯、双舵机） | `PARTIAL`（virtual-device；旧 SCS 包计数未独立复核）；物理硬件 `NOT RUN` | [查看](2026-10-29-auto-dance-firmware/) |
| 2026-10-30 | 同一固件的 browser-QEMU 舵机消费复核与旧包计数降级 | `PASS`（virtual-device：present/goal 位置变化）；物理硬件 `NOT RUN` | [查看](../esp-emulator/2026-10-30-stackchan-dance-cardputer-adv-all-keys/) |
