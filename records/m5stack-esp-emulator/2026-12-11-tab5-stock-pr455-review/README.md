# PR #455 Tab5 原版冷启动证据评审

- 日期：`2026-12-11`
- 结果：`PASS`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5agent/m5stack-esp-emulator/pull/455
- 源码版本：`m5agent/m5stack-esp-emulator @ 09ec7740`（评审基线 `d8e29711`，PR 分支 `t3/tab5-stock-t4`）
- 环境：macOS 主机；独立 Device Service 实例（独立状态目录与控制凭据）；esp32sim `7dfcf70e`、P4 可执行文件 `970e9ec4…`；Tab5 自动面板 `m5stack-tab5-auto`

## 结论

该 PR 以文档和本机测量记录 98TAB5 1.3.0 与 M5TabOS 0.9.2 在 esp32sim 上的冷启动，
按 `virtual-device validation` 层级成立：固件身份、帧内容、串口标记和输入收据可复现，
结论未越界为物理硬件或全外设通过。评审在另一实例独立重跑后合并，合并提交
`09ec7740a6e77b13b6b2816640c800c5bd19544b`。

评审新增一处更正：M5TabOS 串口的 PPA 填充不符是 esp32sim P4 PPA 模型的
填充颜色格式缺陷，不是应用问题。已在 `runtime-model-gap-register.md` 登记缺口和
关闭条件，并在 `project-backlog.md` 增加待办；PR 内的 PASS 仅覆盖 CPU 清屏回退路径。

## 关键证据

- 固件身份：98TAB5 下载 `ea4fb088…`（与作者 `SHA256SUMS.txt` 一致）、规范化 `35c63632…`；
  M5TabOS 下载 `f880f4cf…`、规范化 `92007109…`。
- 独立重跑（无卡 98TAB5）：18.663 秒得到缺盘帧，PNG SHA-256
  `166763d0d89cfbaf89ed165d5a6e0214b2e604a94516b906d7bfafdfb56b2d13`，与 PR 三个会话同帧。
- 独立重跑（M5TabOS 离线）：欢迎页 8.450 秒 `d0a7aeddfcd4…`，离线向导第三页选择后
  `4533a6767895…`，主页约 16.0 秒，`Ajustes` 帧 `cbf7604547d92baf…` 与 PR 完全一致，
  返回主页且哈希与进入前一致；串口含 `M5tabOS 0.9.2 iniciado - boot concluido`、
  `abrindo 'Ajustes'`、`fechando 'Ajustes'`。
- PPA 判断依据：模型按输出字节数截断 `BLEND_FIX_PIXEL`（`esp-periph/src/ppa.rs`）；
  ESP-IDF `ppa_transform` 的硬件 golden 图中 ARGB8888 `0xFF,0xD0,0x00` 的 RGB565 边框
  为 RGB(255,211,0)，即引擎完成转换。模型会写出 `0xD000`，M5TabOS 读到 `0x0c18`
  而非 `0x0863`。
- 检查：`test_docs*.py` 51/51、`project_snapshot.py --check`、三个校验器、
  `git diff --check`、`check_pr_scope.py`（PASS）以及 PR 的 GitHub 检查（两项通过）。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：两次独立会话的摘要、证据 ZIP 与三张关键帧

## 未覆盖项

- 物理 Tab5、真实 PC-98 系统盘、FAT16 菜单重跑（本轮只按任务要求重跑无卡冷启与 M5TabOS 交互）。
- Camera、BLE、ESP-NOW、其它面板档案、浏览器 WASM：PR 已声明 `NOT RUN`，评审未补充。
- PPA 填充修复本身：只登记缺口，未修改 esp32sim。
