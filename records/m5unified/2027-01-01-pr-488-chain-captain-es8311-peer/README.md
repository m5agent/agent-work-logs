# M5Unified #488 评审：ChainCaptain 共享 ES8311 在 Speaker/Mic 回调间保留对端时钟

- 日期：`2027-01-01`
- 结果：`PARTIAL`（虚拟设备验证 PASS；实机 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/488 （作者 `ainyan03`，follow-up to #465）
- 源码版本：`m5stack/M5Unified` base `eafa3f56436bb6e1f1a188a5f62d8ce2deda980a`，PR head `2294a0e9f91446ff1d3f5fc499700e51accd54f2`；`m5stack/M5GFX` `0.3.3` @ `7e0ca26`
- 环境：本机 Device Service，`esp32sim` 虚拟设备 `chain-captain`（ESP32-S3，board=32）；Arduino-ESP32 `m5stack:esp32 3.3.10-a`，`arduino-cli` 1.6.0

## 结论

改动与描述一致，未发现阻塞问题。在虚拟 ChainCaptain 上对照 base / PR head 复现了共享 ES8311 的根因：base 在 Speaker 运行中打开 Mic 会写 `0x01=0xBA` 清掉 DAC 时钟，在 Mic 运行中打开 Speaker 或 Speaker.begin() 失败回滚会写 `0x01=0xB5` 清掉 ADC 时钟，Mic 关闭时还会写 `0x00=0x00` 切断整个 codec；head 在对应路径改为写 `0x01=0xBF` 保留双方时钟，关闭一端时只关闭本地 DAC/ADC 并在对端仍运行时恢复对端时钟掩码（`0x01=0xBA` / `0xB5`），保留音频供电 M5IOE1 G5 且只在 speaker 使能成功时拉高 PA GPIO21。写失败传播与 active 标志置位顺序经代码级核对。结论覆盖到 `virtual-device validation` 加 `code-level verification`；实机 `hardware validation` 为 NOT RUN。

## 关键证据

- 构建或运行：base / PR head 探针均在本机以 `m5stack:esp32:m5stack_chain_captain` 编译通过，0 告警；PR CI 37/37 pass。
- 产物或部署：merged BIN SHA256 见 `evidence/build.txt`。
- 虚拟 ChainCaptain 执行（寄存器经 guest I2C 回读，供电/PA 读 M5IOE1 G5 与 GPIO21）：
  - Speaker 运行中 `Mic.begin()`：base `0x01=BA`（DAC 时钟被清）；head `0x01=BF`（保留），`0x12=00` 等 Speaker 寄存器不变。
  - Speaker 仍运行 `Mic.end()`：base `0x00=00, 0x01=BA, 0x0D=FC`；head `0x00=80, 0x01=B5, 0x0D=01, 0x0E=6A`，G5=1、GPIO21=1。
  - Mic 运行中 `Speaker.begin()`：base `0x01=B5`（ADC 时钟被清）；head `0x01=BF`（保留），`0x0E=02, 0x14=10, 0x17=FF, 0x1C=6A` 不变。
  - Mic 仍运行 `Speaker.end()`：base `0x12=00, 0x01=B5`；head `0x12=02, 0x01=BA, G5=1, GPIO21=0`。
  - Mic 录音中 `Speaker.begin()` 失败（无效输出引脚或 I2S0 被占用两种触发）：base 回滚后 `0x01=B5` 清掉 ADC 时钟；head 回滚后 `0x01=BA`、`0x12=02`、G5=1、GPIO21=0，Mic 保持 running。
- 日志、测量或协议：`evidence/serial-base.txt`、`evidence/serial-head.txt`；会话 ID 见 `run.json`。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/488#issuecomment-8277411642
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建元数据、base/head 串口日志
- `patches/0001-pr488.diff`：PR 完整 diff（对 base `eafa3f5` `git apply --check` 通过）
- `code/probe/pr488_probe.ino`：可重建探针

## 未覆盖项

- `hardware validation`：NOT RUN。本机无对应实机；真实 ES8311 模拟声学、PCM 采集/播放内容与电气特性未测（作者正文的实机结果未由本记录独立复现）。
- 虚拟设备只建模 ES8311 寄存器文件、M5IOE1 G5 与 GPIO21，不验证真实音频 PCM 波形。
- I2C / M5IOE1 写失败传播：未在虚拟设备注入；仅代码级核对（`digitalWrite`/`in_i2c_bulk_write` 返回 false 时 enable 返回 false，GPIO21 与 active 标志仅在成功后置位）。
- 其他板卡未改动，未做额外运行时回归；外部 I2S Speaker/Mic 配置（不挂内置回调）仅代码级检查。
- 并发 `Mic.begin()` 与 `Speaker.end()` 竞态：未执行。
- 本地 ESP-IDF 组件构建：NOT RUN（由 PR CI 37/37 覆盖）。
