# 视觉主机第 3 批（AtomS3R-CAM）+ 剩余主机/Unit 接入计划

- 日期：`2026-11-02`
- 目标仓库：`m5agent/m5stack-esp-emulator`
- 层：内部
- PR：[#81](https://github.com/m5agent/m5stack-esp-emulator/pull/81)（已合入）、[#82](https://github.com/m5agent/m5stack-esp-emulator/pull/82)（已合入）
- 结果等级：`virtual-device`（boot/display），camera `blocked`；`hardware NOT RUN`

## 结论

1. AtomS3R-CAM（`atoms3r-cam` / machine `m5atoms3rcam`，补丁 `0112`）已登记：
   官方 UIFlow2 v2.5.4 `1897200000000003117`（SHA-256 `1b29cc3d…`）同 guest
   启动、`M5.getBoard()=144`、128×128 GC9107 初始化；guest I2C 扫描到
   `0x21`、GC0308 `PID 0x9b`。**原厂 `camera.init/capture` 仍返回
   `ESP_ERR_NOT_SUPPORTED`**，矩阵 case 的 PASS 只表示探针到达预期 blocked 状态。
2. 剩余仅视觉主机与 150 款未登记 Unit 的逐型号事实/所需模型/批次顺序写入
   `docs/plans/2026-11-02-remaining-visual-hosts-and-units.md`。
   关键事实：唯一仍具官方 UIFlow2 的是 Basic v2.7（`UIFlow2.0 Core`）；
   StickV 为 K210；三个 AtomS3R 组合件不是独立 host；其余仅有社区/UIFlow1 固件。

## 证据

- `docs/evidence/2026-11-02-atoms3r-cam-host/{README.md,summary.json}`
- `docs/plans/2026-11-02-remaining-visual-hosts-and-units.md`
- 平台测试 `1729` 通过（`10` skipped）；四个生成器 check PASS；两 PR CI 全绿后合入。

## 未覆盖

- 相机帧数据面（SCCB/初始化路径）、IR GPIO47、Grove Unit、USB CDC、物理光学/电气。
- 剩余 11 款主机与 150 款 Unit 尚未接入。
