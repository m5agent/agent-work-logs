# M5Unit-NFC #9 第七轮：M5StampC3U 自动识别与参考主机测试归属

- 日期：`2026-12-07`
- 结果：`REVIEW`（code-level 复核；物理硬件与 virtual-device 均 `NOT RUN`）
- 工作类型：`issue_reply`
- 问题来源：<https://github.com/m5stack/M5Unit-NFC/issues/9#issuecomment-7487437494>
- 本轮回复：<https://github.com/m5stack/M5Unit-NFC/issues/9#issuecomment-7487728088>
- 上游仓库：`m5stack/M5Unit-NFC`（issue 保持 OPEN，仅回帖）
- 引用源码：M5GFX `0.3.1`、M5Unified `0.3.1`、M5Unit-NFC `main`（`src/unit/unit_ST25R3916.cpp`）、
  U216 原理图文本（`m5stack-schematics-text`）

## 结论

1. **`M5StampC3U` 是预期结果，且不影响 I²C 配置。** ESP32-C3 目标下 M5Unified 的编译期
   fallback 直接返回 `board_M5StampC3U`；M5GFX 的 C3 family detector 只要 USB Serial/JTAG
   的 SOF 计数在前进（任何通过原生 USB 连接的 C3 都满足）就无条件 confirm 为 StampC3U，
   无法区分第三方 C3 板。NVS 里的 `board:135` 只是 hint，检测在本次启动仍然重跑并再次
   match。该板描述符声明无内部 I²C、无 pin 映射；作者自己在不调用 `M5.begin()` 的对照里
   得到完全相同的 `1E,07`，已足以排除该识别为原因。
2. **本机不能做参考主机。** 无 U216、无 Atom Lite、无 ESP32-C3；线程里的 Atom Lite 参考
   trace 来自维护者 GOB52，作者的单元只能经 M5Stack support/维护者在该配置上跑。单板不需要
   寄送。
3. **新日志的读法（本轮唯一新增的技术事实）：** `readICIdentity()` 进入时清零 `type/rev`，
   所以 `1E,07` 只可能由“读完成”的那次尝试打印；日志中只有一条 `[259]`，说明 5 次尝试里
   多数成功返回了字节。即加上 5 V 后读通路是通的，稳定返回 `0xF7`，与“读方向死了/NACK 风暴”
   是不同症状。
4. **撤回：** 此前把间歇 NACK/`endTx=5` 归因到模块（接触/边沿/供电）的部分结论建立在作者
   现在声明为“未供电”的那些 run 上，本轮明确撤回该归因。若 WROOM-32U 那次也在未供电之列，
   C3 主机就不能算已排除。

## 关键证据

- 新增评论与日志：`evidence/issue-comment-excerpt.log`
- M5GFX 0.3.1 C3 检测器：`evidence/m5gfx-0.3.1-c3-family-detector.txt`
- M5GFX NVS hint 流程：`evidence/m5gfx-0.3.1-nvs-hint.txt`
- M5Unified 0.3.1 C3 fallback / 空 I²C pin 表 / board 135 的 GPIO9：`evidence/m5unified-0.3.1-board135.txt`
- M5Unit-NFC `begin()` 重试与 `readICIdentity()`：`evidence/unit-st25r3916-begin-retry.txt`
- 本机 Device Service profile 清单：`evidence/device-profiles.txt`

## 文件

- `report.md`：完整分析与证据链
- `run.json`：结构化记录
- `evidence/`：日志摘录与源码片段

## 未覆盖项

- 作者单元在已知良好主机（Atom Lite）上的行为 — `NOT RUN`，需 support/维护者执行。
- 事务期间的 VCC_3V3 与边沿捕获 — `NOT RUN`；但 SDA/SCL 空闲 3.3 V（R3/R4 2.2 kΩ 上拉到
  VCC_3V3）已足以说明该次测量时模块 3.3 V 轨是起来的，`未供电` 分支不能解释新日志。
- 作者哪些历史 run 未供电 — 未确认，已在评论中索取。
