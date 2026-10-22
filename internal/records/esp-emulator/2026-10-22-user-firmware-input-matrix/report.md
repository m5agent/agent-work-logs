# 用户与社区固件烧录及按键回归报告

## 背景

继续扩大 M5Burner 用户/社区固件样本，并通过 Device Service `/api/v1` 同时验证烧录、启动、画面和按键响应。

## 样本

| 设备 | 固件 | 类型 | 版本 |
| --- | --- | --- | --- |
| StickS3 | M5Launcher M5StickS3 | COMMUNITY | 2.8.0 |
| StickS3 | PulseOS for M5Stick S3 | COMMUNITY | 1.4 |
| Cardputer ADV | WiFi & BLE Radar ADV + channel scanner | COMMUNITY | 3.1 |
| Cardputer ADV | Cardputer-Adv User Demo | OFFICIAL | v0.3 |
| Cardputer ADV | GAME Piano Tiles ADV | COMMUNITY | 2.0 |
| Cardputer ADV | WiFi Remote Display ADV | COMMUNITY | 1.1 |
| Cardputer ADV | M5Gemini | COMMUNITY | 3.0 |

## QMP 键盘修复

原实现：

```c
uint8_t event = down ? 0x81 : 0x01;
m5sw_keyboard_event(event);
```

这会让 A、B、Enter、方向键全部变成同一个 TCA8418 事件。

修复后：

- 字母映射到 Cardputer ADV 的 4x14 键位矩阵；
- Enter、Space、Tab、Backspace 映射到各自物理位置；
- 方向键通过 FN + 对应键组合发送；
- 事件按 TCA8418 的 7x10 原始行号/列号编码。

PulseOS 复测表明 A 和 B 现在能触发不同状态，说明修复已进入真实固件输入路径。

## 回归结果

| 固件 | 烧录/启动 | 初始画面 | 按键结果 |
| --- | --- | --- | --- |
| M5Launcher | PASS | 黑屏末帧 | A 无变化 |
| PulseOS | PASS | 菜单 | A 改变画面，B 返回 |
| WiFi & BLE Radar | PASS | 应用画面 | Right 无变化 |
| Cardputer-Adv User Demo | PASS | “Any Key to Start” | A/Enter/Right 无变化 |
| Piano Tiles | PASS | 游戏标题画面 | Enter 进入游戏画面 |
| WiFi Remote Display | PASS | 应用画面 | Enter/Right/A 无变化 |
| M5Gemini | PASS | 启动画面 | Enter 进入 Settings |

### 第二批跨设备样本

| 固件 | 烧录/启动 | 输入结果 |
| --- | --- | --- |
| CoreS3 M5Launcher | PASS | 启动后提前停止，输入未执行 |
| CoreS3 SecuriSuite | PASS | 启动后提前停止，输入未执行 |
| StopWatch BadgeOS | PASS | 触摸改变画面 |
| StopWatch ChroneCore | PASS | A 键改变画面 |
| StopWatch M5 Dino | PASS | A 键开始游戏 |

CoreS3 的 M5Launcher 和 SecuriSuite 没有出现 panic，但会话在输入前结束，需要单独追 QEMU 退出原因。

### 3 分钟持续输入

| 固件 | 周期输入 | 结束状态 | 不同帧数 |
| --- | --- | --- | --- |
| BadgeOS | A 键与触摸交替 | running | 3 |
| ChroneCore | A 键与触摸交替 | running | 9 |
| M5 Dino | A 键与触摸交替 | running | 3 |

这证明上述三个 StopWatch 固件不是只启动一帧，而是能在持续输入和渲染中保持运行。

## Piano Tiles 画面问题

Piano Tiles 的原生帧为 240x135，但内容只覆盖画面左侧约 135 像素宽，右侧为黑区。根据 M5GFX 的 Cardputer ADV 配置，面板自然方向为 135x240，偏移为 `(52, 40)`，启动旋转为 1。当前 QEMU 面板模型使用 320x240 内存和固定横屏裁切，无法同时正确处理该应用使用的竖屏窗口。

该问题已判定为模拟器显示几何问题，不归因于固件；继续修正面板 GRAM、MADCTL 与旋转映射后再回归。

## 验证边界

本次使用 QEMU 虚拟按键和帧哈希变化作为输入证据，不是触摸/键盘硬件电气验证。部分应用可能需要更明确的键位、组合键或初始化完成条件，不能仅凭一次无变化判断应用故障。

## 后续

1. 为 Cardputer-Adv User Demo 检查 TCA8418 FIFO 是否被消费，以及应用是否使用不同的键盘路径。
2. 给 WiFi Radar 和 Remote Display 增加完整键位遍历。
3. 修复 Bruce 的 guest Flash/LittleFS 写后可见性。
4. 继续定位 AdvanceOS 的整数除零。
