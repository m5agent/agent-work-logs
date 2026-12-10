# #133 第六轮：reset_pin 与芯片复位的行为对照

## 1. 输入

作者 `p0macs` 在 `2026-12-10T14:34:10Z` 给出四项观察（原文见
`evidence/author-comment-17.txt`）：

| # | 观察 | 对上一轮结论的作用 |
| --- | --- | --- |
| 1 | Easyloader 镜像断电后仍正常出图 | 硬件/供电轨正常；厂商镜像具备冷启动初始化能力 |
| 2 | 去掉 `reset_pin` 后：Easyloader→ESPHome 仍能出图，断电后仍 `invalid frame` | 排除 GPIO21 脉冲是冷启动失败的原因；冷启动失败与“是否拉复位脚”无关 |
| 3 | 已出图状态下按 “Reset device” 又出现 `invalid frame` | 与“状态留在模组”部分冲突，取决于当时配置是否仍含 `reset_pin` |
| 4 | `vertical_flip` ON/OFF 图像位置完全一致 | ESPHome 的 init 后寄存器写入至少有一项在该模组上无效 |

上一轮已确认：`total_cnt` 与 `Allocating` 证明 76800 / 307200 覆盖生效；QVGA 出图、VGA 失败；
刷写顺序依赖（Easyloader 后立刻刷 ESPHome 能出图，再刷或断电失败）。

## 2. 代码层事实

### 2.1 去掉 reset_pin 不等于不复位

`esp_camera_init()` → `camera_probe()`，在探测完成后无条件执行：

```
esp_camera.c:273  ESP_LOGD(TAG, "Doing SW reset of sensor");
esp_camera.c:274  vTaskDelay(10 / portTICK_PERIOD_MS);
esp_camera.c:276  return s_state->sensor.reset(&s_state->sensor);
```

该 PID 的 `reset()`（`mega_ccm.c:56-63`）是 SCCB 写 `0x0102←0x00`、`0x0102←0x01`，再延时 1 s。
因此去掉 `reset_pin` 只去掉了 `esp_camera.c:219-222` 的 GPIO 脉冲，软件写入仍在每次启动执行。

### 2.2 这条写入不会清掉“能让流工作”的状态

“Easyloader → ESPHome” 的成功开机同样执行了上述 `0x0102` 写入；写入后仍能出图。
所以在“状态位于模组”的前提下，`0x0102` 不是清除者。清除者是模组断电（第 1 项），
以及第 3 项中尚未确定的那条复位路径。

### 2.3 冷启动没有完整初始化

`mega_ccm` 对该 PID 只写 `0x0102`、`0x0120`、`0x0121`、`0x0200/0x0201`、`0x012A`
和少量图像控制；`get_reg`/`set_reg`/`set_pll` 均为 `NULL`。
`mega_ccm_settings.h:13-17` 的 `mega_ccm_default_regs` 只有两项且从未被引用
（`grep -rn mega_ccm_default_regs` 只命中定义）。因此冷模组只得到局部写入，
无法从默认态重建为 JPEG/QVGA。

### 2.4 vflip 写入在该模组上不可见

ESPHome 在 init 后调用 `s->set_vflip(...)` / `s->set_hmirror(...)`
（`esp32_camera.cpp:522-523`），`mega_ccm` 对应写 `0x012B` / `0x012C`。
作者实测 ON/OFF 完全一致，说明该写入在该模组上没有产生效果。推论：
“驱动写了格式/分辨率寄存器”不能作为“冷模组已进入 JPEG”的证明；
`NO-SOI` 与“冷模组仍处于默认输出模式”相容。

## 3. 候选解释与排除

| 候选 | 判定 | 依据 |
| --- | --- | --- |
| A. GPIO21 复位脉冲导致冷启动失败 | 排除 | 第 2 项：去掉 `reset_pin` 后冷启动仍失败 |
| B. 帧缓冲/分辨率配置未生效 | 排除 | 上一轮 `total_cnt`/`Allocating` 互证，QVGA 出图 |
| C. 模组断电后无法被 ESPHome 初始化（缺寄存器序列表） | 保留 | 2.3 + 第 1/2 项；厂商镜像能冷启动 |
| D. 普通芯片复位也会丢状态（状态由刷写过程产生） | 待定 | 仅当第 3 项测试已去掉 `reset_pin` 时成立；需作者确认 |
| E. vflip 差异导致失败 | 排除 | 第 4 项两项设置均失败/均出图一致，vflip 只是无效写入 |

C 与 D 的区别决定下一步：C 是固件侧缺初始化序列（修 driver/示例即可）；
D 说明刷写工具与普通复位路径的行为不同，需要对比两条启动路径的日志。

## 4. 下一轮判别（已写入评论）

1. 确认第 3 项测试时 YAML 是否仍含 `reset_pin: GPIO21`。
2. 在可出图状态下分别用 ESPHome API/OTA Restart 与面板 “Reset device”，比较是否都破坏状态。
3. 若两者都破坏：取同一 build 的“成功启动”和“冷启动失败”两份从 ROM banner 到 `cam config ok`
   的日志，对比 `cam_hal`/`mega_ccm` 行序与条数。
4. 长期修复在固件侧：把厂商 Easyloader 的冷启动初始化序列补进 ESPHome 路径；
   已向 @parker-int64 询问 Easyloader 源码/初始化表，逻辑分析仪抓 GPIO17/41 的 SCCB 亦可恢复。

## 5. 证据等级与限制

- 证据等级：`code-level verification`（ESPHome 2026.11.2 / esp32-camera v2.1.7）+ 作者运行时观察。
- hardware `NOT RUN`：本机无 Unit CamS3-5MP。
- virtual-device `NOT RUN`：Device Service 45 个 profile 无该机型，模拟器不建模 DVP 取帧。
- 模组寄存器不可读（`get_reg == NULL`），“冷模组处于何种模式”是推断而非测量。
- 厂商 Easyloader 无源码，其初始化序列未知。
