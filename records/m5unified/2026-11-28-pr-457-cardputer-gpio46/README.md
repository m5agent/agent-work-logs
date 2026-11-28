# M5Unified #457 板卡探测后释放 GPIO46（Cardputer / Cardputer ADV / PaperMono）

- 日期：`2026-11-28`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/457 （修复 #456）
- 源码版本：`ainyan03/M5Unified @ 3ee22c7065a3ec66929eb0fc30de27313aeb431e`，base `m5stack/M5Unified @ 24a35357b16809fff83b14a2d0a83a3bdd702ac4`
- 环境：本机 Device Service（`esp32sim`：cardputer / cardputer-adv；`qemu`：papermono）、arduino-cli 1.6.0、Arduino-ESP32 3.3.13、M5GFX 0.3.0（`28d47949bdc84f30881623476f555398e2194313`）

## 结论

PR 与 #456 的根因一致，覆盖了全部三块把 GPIO46 作为麦克风数据输入的板卡；`M5.begin()` 之后
GPIO46 被配置为下拉输入（M5GFX 0.3.0 的实现是“开漏 + 输出高 + 下拉”，引脚实际为高阻），
PaperMono 运行时读回 `IN46=0`，说明不再被推高。

作者选择 `input_pulldown` 而不复用 `gpio46_backup.restore()` 的理由也得到验证：把 GPIO46
在 `M5.begin()` 前保存为推挽高输出后，restore-only 变体仍然保持推挽高输出，PR 版本则释放为
下拉输入。

未发现阻塞问题。证据等级为 `virtual-device validation`（寄存器/引脚配置层，其中释放效果在
qemu 后端可见）+ `code-level verification`。

## 关键证据

- 冷启动、`M5.begin()` 之后（三块虚拟板）：基线 `OD=0, PD=0`，PR `OD=1, PD=1`；PaperMono
  的 `IN46` 由 1 变为 0，Cardputer / Cardputer ADV（`esp32sim`）因模型不建模 `PAD_DRIVER`
  仍读到 1，只能确认配置路径。
- “已保存为推挽高输出”对照：PR 版本 `OD=1, PD=1, IN46=0`；restore-only 变体
  `OD=0, PD=0, IN46=1`（PaperMono）。这验证了 PR 的设计前提。
- 构建：base / PR / 两个对照变体均用同一 sketch、同一 FQBN `esp32:esp32:m5stack_cardputer`
  构建通过，0 warning；PR 的 20+ CI job（IDF 5.2.6/5.3/6.1、Arduino 3.0.7–4.0.0、多目标）全部 pass。
- 原始串口日志、合并 BIN 与 sketch 的 SHA-256 见 `evidence/`。

## 文件

- `report.md`：完整评审与对照实验报告
- `run.json`：结构化记录
- `evidence/`：10 份串口原始日志、寄存器汇总表、SHA-256 清单、音频注入失败回执
- `patches/0001-pr457-release-gpio46.diff`：PR 的源码改动（可对 base `24a3535` 应用）
- `patches/0002-comparison-restore-only.diff`：评审对照用的 restore-only 变体（非建议提交）
- `code/m5u457/`：冷启动寄存器检查 sketch
- `code/m5u457pre/`：预置推挽高输出后的对照 sketch

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/457#issuecomment-7239682073
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。
- 公开记录：https://github.com/m5agent/agent-work-logs/commit/78de3222537a7b3a1317ff52d4d944561600b777

## 未覆盖项

- `hardware validation`：`NOT RUN`。本机测试中心没有 Cardputer / Cardputer ADV / PaperMono 实机。
- 常量 PCM 症状：`NOT RUN`。两个运行时都不建模 ESP32 输出与 ES8311/PDM 数据线的对驱。
- 麦克风音频回环：`NOT RUN`。`esp32sim` 不支持 `audio.inject`（`not_supported_on_runtime`），
  `M5.Mic.record()` 能启动但采到的样本为全 0，不能作为音频正确的证据。
- 其他 GPIO46 板卡（CoreS3、StampS3、StopWatch、电源保持板）未执行回归：代码路径未改动。
- ESP-IDF 本地构建未运行（PR CI 的 5.2.6 / 5.3 / 6.1 job 已通过）。
