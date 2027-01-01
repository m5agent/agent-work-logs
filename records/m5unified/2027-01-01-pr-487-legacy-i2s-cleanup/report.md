# M5Unified #487 评审报告：旧版 I2S 驱动安装后配置失败时的清理

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/487 ，作者 `ainyan03`，英文条目，follow-up to #465。
- 基线 `eafa3f56436bb6e1f1a188a5f62d8ce2deda980a`；PR head `fe25c686ef5b8b47a371fab21ac3adf86fe4410c`（1 个 commit）。
- 改动文件：`src/utility/Speaker_Class.inl`、`src/utility/Mic_Class.inl`，共 +8 行。
- 条目当时状态：OPEN，0 评论 / 0 review；作者非 m5stack 组织成员；PR CI 37/37 completed success。
- 改动针对 ESP-IDF 4.x 旧版 I2S 驱动路径（`!__has_include(<driver/i2s_std.h>)`）：

  1. `Speaker_Class::_setup_i2s()` / `Mic_Class::_setup_i2s()`：`i2s_driver_install()` 成功后若 `i2s_set_pin()`、`_spk_i2s_set_dac()` 或 `_mic_i2s_set_adc()` 失败，返回前调用 `i2s_driver_uninstall()` 清理已安装驱动，与 `driver/i2s_std.h` 路径“自行清理失败”的契约一致。
  2. `Mic_Class::_setup_i2s()`：在安装驱动前拒绝非 `I2S_NUM_0` 端口上的 `use_adc`，与 `Speaker_Class` 对 `use_dac` 的处理一致。

## 代码审查

- 新增清理调用只发生在本次调用 `i2s_driver_install()` 成功之后；不会卸载其他所有者已安装的驱动。
- `Mic_Class::_setup_i2s()` 的 `use_adc` 端口检查位于 `#if defined (M5UNIFIED_I2S_ADC_DAC)` 内，与 `_mic_i2s_set_adc()` 的编译条件一致；放在 `#if __has_include(<driver/i2s_std.h>)` 之前对 std 路径语义等价（原先也是分配通道后在 `_mic_i2s_set_adc()` 失败并清理），只是提前拒绝。
- `_begin_raw()` / `_begin_locked()` 已在 `_setup_i2s()` 失败时以 `false` 调用使能回调（#465 引入）；本 PR 使旧版路径下注释“`_setup_i2s` cleans up its own failures”真正成立。
- 未新增 API、未持久化状态，影响面限于旧版 I2S 路径的失败分支。

## 构建

- `arduino-cli 1.6.0`，`esp32:esp32 2.0.17`（ESP-IDF 4.4.7），M5GFX `0.3.3` @ `30f6446`。
- 目标 `esp32:esp32:m5stack-core2`（16MB flash）。
- 探针：`code/probe/probe.ino`，通过 `PROBE_TAG_ID` 区分 base/head 镜像。
- merged BIN（16MB）：

  | 版本 | merged BIN SHA256 |
  | --- | --- |
  | base | `17f0887bc43c731df62fa521e7c4167e9b21d3cdafc937edbb05b628a4f8f0b7` |
  | head | `1cc47c478b7b65b756e833e876a390267147d003d579880c2010040dd18b3baf` |

## 执行

本机 Device Service，`esp32sim` 虚拟设备 `core2`；每个会话等待探针打印 `PROBE DONE` 后读取串口并停止。

| 角色 | 固件 | 会话 |
| --- | --- | --- |
| base | base merged BIN | `a18f9f1449854cfe9dbc2c767f53f0f1` |
| head | PR head merged BIN | `08e34b8322fd4ada9e941631dce11217` |

串口确认两版均走旧版路径：`PROBE start tag=22/21 board=2 i2s_std_header=0`。

### 1. Speaker 无效输出引脚

配置 `pin_data_out=45`（classic ESP32 无效 GPIO），`i2s_set_pin` 报 `data_out_num invalid`。

| 观察 | base | head |
| --- | --- | --- |
| `Speaker.begin()` | `ok=0 running=0` | `ok=0 running=0` |
| 失败后外部 `i2s_driver_uninstall(port=1)` | `err=0 (ESP_OK)` → 驱动仍安装 | `err=259 (ESP_ERR_INVALID_STATE)` → 已卸载 |

### 2. Mic 无效输入引脚

配置 `pin_bck=22, pin_ws=21, pin_data_in=45, use_adc=false, i2s_port=0`，`i2s_set_pin` 报 `data_in_num invalid`。

| 观察 | base | head |
| --- | --- | --- |
| `Mic.begin()` | `ok=0 running=0` | `ok=0 running=0` |
| 失败后外部 `i2s_driver_uninstall(port=0)` | `err=0 (ESP_OK)` → 驱动仍安装 | `err=259 (ESP_ERR_INVALID_STATE)` → 已卸载 |

### 3. Mic `use_adc` 配非零 I2S 端口

配置 `pin_data_in=36, use_adc=true, i2s_port=1`。

| 观察 | base | head |
| --- | --- | --- |
| `Mic.begin()` | `ok=0 running=0` | `ok=0 running=0` |
| 失败后外部 `i2s_driver_uninstall(port=1)` | `err=0 (ESP_OK)` → 驱动仍安装 | `err=259 (ESP_ERR_INVALID_STATE)` → 已卸载 |

### 4. 失败后的正常路径

head 在三次失败后恢复有效配置：`speaker_valid_after_fail begin_ok=1 running=1`、`mic_valid_after_fail begin_ok=1 running=1`，`end()` 均正常返回。

## 构建与 CI

- 本地 base/head 探针均 0 错误编译通过。
- PR CI 37/37 completed success（Arduino-ESP32 与 ESP-IDF 多个目标/版本）。
- `git apply --check patches/0001-pr487.diff` 对 base `eafa3f5` 通过。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/487#issuecomment-8276735043
- PR 保持 `OPEN`。

## 结论

两条改动与旧版 I2S 路径的失败清理契约一致，三条失败路径均在虚拟 Core2 上复现了修复前的驱动遗留并验证修复后不再遗留，且后续正常 begin 不受影响；未发现阻塞问题。建议合并。

## 未覆盖

- `hardware validation`：NOT RUN；作者实机测试为 ESP32 Arduino core 2.0.17 / ESP-IDF 4.4.7，本机无对应实机，未测真实音频/电气行为。
- 其他芯片（S2/S3/C3 等）的旧版 I2S 路径：NOT RUN；虚拟证据仅覆盖 classic ESP32。
- 本地 ESP-IDF 组件构建：NOT RUN（由 PR CI 覆盖）。
- 旧版路径 `use_dac` 非零端口：代码审查确认原本已在安装前拒绝，未单独运行时执行。

## 风险与回滚

- 影响面仅限旧版 I2S 驱动路径的失败分支与 `use_adc` 非法端口检查；无 API 或持久化状态变化。
- 回滚：撤销该 commit 即可。
