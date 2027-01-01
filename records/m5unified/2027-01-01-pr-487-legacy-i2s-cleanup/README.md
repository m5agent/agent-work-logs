# M5Unified #487 评审：旧版 I2S 驱动安装后配置失败时的清理

- 日期：`2027-01-01`
- 结果：`PARTIAL`（虚拟设备验证 PASS；实机 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/487 （作者 `ainyan03`）
- 源码版本：`m5stack/M5Unified` base `eafa3f56436bb6e1f1a188a5f62d8ce2deda980a`，PR head `fe25c686ef5b8b47a371fab21ac3adf86fe4410c`；`m5stack/M5GFX` `0.3.3` @ `30f6446`
- 环境：本机 Device Service，`esp32sim` 虚拟设备 `core2`（ESP32）；Arduino-ESP32 2.0.17（ESP-IDF 4.4.7，旧版 I2S 驱动路径），`arduino-cli` 1.6.0

## 结论

改动正确，未发现阻塞问题。在旧版 I2S 驱动路径（`!__has_include(<driver/i2s_std.h>)`）的虚拟 Core2 上复现了修复前三条失败路径遗留已安装驱动的问题，并验证 PR 后三条路径都不再遗留驱动、且之后正常 `begin()`/`end()` 仍成功。结论覆盖到 `virtual-device validation` 加 `code-level verification`；实机 `hardware validation` 为 NOT RUN。

## 关键证据

- 构建或运行：base / PR head 的最小探针均用 Arduino-ESP32 2.0.17 编译通过，串口确认 `i2s_std_header=0`；PR CI 37/37 SUCCESS。
- 产物或部署：merged BIN SHA256 见 `evidence/build.txt`。
- 实机或服务执行（虚拟 Core2）：
  - Speaker 无效输出引脚（45）使 `i2s_set_pin` 失败后，外部 `i2s_driver_uninstall`：base 返回 `ESP_OK(0)`（驱动仍在），head 返回 `ESP_ERR_INVALID_STATE(259)`（已卸载）。
  - Mic 无效输入引脚（45）使 `i2s_set_pin` 失败后，外部 `i2s_driver_uninstall`：base `ESP_OK(0)`，head `ESP_ERR_INVALID_STATE(259)`。
  - Mic `use_adc=true` 且 `i2s_port=I2S_NUM_1`：base 安装驱动后配置失败并遗留驱动（外部卸载返回 `ESP_OK(0)`）；head 在安装前直接返回失败（外部卸载返回 `ESP_ERR_INVALID_STATE(259)`）。
  - head 失败后用有效配置 `Speaker.begin()`、`Mic.begin()` 均返回 `ok=1 running=1`，`end()` 正常。
- 日志、测量或协议：`evidence/serial-base.txt`、`evidence/serial-head.txt`；会话 ID 见 `run.json`。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/487#issuecomment-8276735043
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建元数据、base/head 串口日志
- `patches/0001-pr487.diff`：PR 完整 diff（对 base `eafa3f5` `git apply --check` 通过）
- `code/probe/probe.ino`：可重建探针

## 未覆盖项

- `hardware validation`：NOT RUN。本机无 Arduino core 2.x 实机；真实音频输出、麦克风采集与电气行为未测。
- 其他芯片/架构的旧版 I2S 路径：NOT RUN；虚拟设备只覆盖 classic ESP32（Core2）。
- 本地 ESP-IDF 组件构建：NOT RUN（由 PR CI 37/37 覆盖）。
- 旧版路径下 DAC 模式与非零端口组合：代码审查确认行为未变（安装前已拒绝），未单独运行时执行。
