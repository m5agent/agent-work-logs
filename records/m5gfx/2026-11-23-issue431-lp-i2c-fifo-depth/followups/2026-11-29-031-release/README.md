# M5GFX #431 后续：0.3.1 发布是否包含 LP I2C FIFO 修正

- 日期：`2026-11-29`
- 结果：`REVIEW`（`code-level verification`；`hardware validation` / `virtual-device validation` 均 `NOT RUN`）
- 工作类型：`issue-followup`（就新评论做只读核实与单条回复）
- 条目：[m5stack/M5GFX#431](https://github.com/m5stack/M5GFX/issues/431)，作者 GOB52，日文，OPEN
- 触发评论：ainyan03 于 `2026-11-29T04:03:51Z` 宣布 M5GFX 0.3.1 已发布（含 #432 修正），
  请更新确认，无问题可关闭
- 源码：tag `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`（`master`，
  merge `#455`），GitHub Release 发布于 `2026-11-29T03:43:19Z`；
  对照 tag `0.3.0`；修正 merge `e88846e`；守卫 merge `1d4f3f9`
- 环境：macOS arm64；本地 ESP-IDF `v6.1` 头文件；Apple clang 21；本机 Device Service 36 个
  profile（无 ESP32-C5）

## 结论

0.3.1 已包含 #432 的修正和 #433 的 `#error` 守卫，发布内容与 11 月 23 日核对的 develop
一致；未发现新的阻塞问题，可以关闭该 Issue。

- `0.3.0` 的 `getFifoLen()` 只看 `SOC_*`，ESP-IDF 6.x 下 LP 端口返回 32。
- `0.3.1` 增加 `I2C_LL_LP_FIFO_LEN` / `I2C_LL_FIFO_LEN` 分支（`common.inl:1483`），
  并把未知宏改为编译失败（#433）。
- 按 ESP-IDF v6.1 实际头文件值执行：C6/P4 `HP 32 / LP 16`、C2 `16`；`writeBytes()`
  的首块上限随之从 32 降为 16（`common.inl:2799-2802`）。
- LovyanGFX `1.3.1`（tag `6b09d5c3…`）的同一函数与 M5GFX 0.3.1 相同。

## 关键证据

- `evidence/tag.txt`：tag/commit、master 归属、Release 时间、四处版本字段（0.3.1 / LGFX 1.3.1）。
- `evidence/fifo-diff.txt`：0.3.0 → 0.3.1 的函数差分；0.3.1 相对 #432 merge 只多 #433 的
  `#error` 守卫。
- `evidence/host-fifo.txt`：从两个 tag 原文抽出 `isLpPort()` / `getFifoLen()`，按 C6/P4/C2
  的 6.x 宏集与 5.x 宏集编译执行；0.3.0 的 LP 返回 32，0.3.1 返回 16。
- `evidence/registries.txt`：检查时 ESP Component Registry 已有 0.3.1；Arduino Library Index
  与 PlatformIO 仍是 0.3.0。
- `evidence/lovyangfx-131.txt`：LovyanGFX 1.3.1 同函数原文。
- `evidence/device-profiles.txt`：36 个 profile、无 C5，以及虚拟验证未执行的原因。

## 未覆盖项

- `hardware validation: NOT RUN`。本机无 C5/C6/P4 实机；#432 的实机数据是作者实测，
  本次未重跑。
- `virtual-device validation: NOT RUN`。无 C5 profile；C6/P4 的板级 I2C 模型是面向板级
  探测的寄存器级 slave，不模拟 LP I2C FIFO 深度，也无法制造 16 字节以上 write 的静默损坏。
- ESP32-C2 的 6.x 运行未验证（仅头文件值与函数求值）。
- 0.3.1 的 Arduino / PlatformIO 分发尚未生效（检查时点），因此“经 IDE 更新后复测”未发生。

## 已发布回复

- <https://github.com/m5stack/M5GFX/issues/431#issuecomment-7250506342>
  （1 条，日文；issue 保持 OPEN，未 close、未 push 源码仓库）
