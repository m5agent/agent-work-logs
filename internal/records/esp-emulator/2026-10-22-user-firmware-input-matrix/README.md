# 用户与社区固件烧录及按键回归

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`
- 源码版本：`esp-emulator @ 5493295`
- 环境：本机 Device Service `/api/v1`、QEMU ESP32-S3、虚拟按键/QMP 输入

## 结论

新增抽测 7 个用户/社区和官方固件，全部完成虚拟烧录并启动，未再出现 QIO 断言、通用断言或 Guru Meditation。

按键测试确认 3 个固件对输入有明确画面响应：PulseOS 的 A 键、Piano Tiles 的 Enter、M5Gemini 的 Enter。另有多款固件启动后停留在静态页面，继续按键未产生画面变化，需要区分应用逻辑、输入映射和启动状态。

本轮同时修复了 Cardputer ADV 的 QMP 键盘编码：原来所有主机按键都固定发送同一个 TCA8418 事件，固件无法区分 A/B/Enter/方向键。修复后按物理矩阵编码发送真实键位，PulseOS 的 A/B 行为已能区分。

## 关键证据

- 7/7 固件 `flash.verified=true`。
- 7/7 会话启动后无 `Failed to set QIE bit`、无 `assert failed`、无 `Guru Meditation Error`。
- PulseOS：`A` 后画面哈希改变，`B` 后返回原画面。
- Piano Tiles：Enter 后出现游戏画面。
- M5Gemini：Enter 后进入 Settings 菜单。
- Cardputer-Adv User Demo：停留在 “Any Key to Start”，本轮按键未触发场景切换，待继续查输入路径。
- 第二轮跨设备 5 个用户/社区固件全部完成烧录；StopWatch 的 BadgeOS、ChroneCore、M5 Dino 均对触摸或按键产生画面变化。
- ChroneCore、M5 Dino、BadgeOS 已连续运行 180 秒并周期注入按键/触摸，三个会话结束时仍为 `running`。
- Piano Tiles 的 240×135 末帧确实只有左侧部分内容，已确认是 Cardputer ADV 面板几何/旋转模型问题，继续修复。

## 文件

- `report.md`：逐固件结果和输入路径分析
- `run.json`：结构化记录
- `evidence/results.json`：完整回归结果
- `evidence/downloads.json`：固件来源、版本和 SHA256
- `evidence/*.png`：关键画面
- `evidence/cross-device-results.json`：CoreS3/StopWatch 第二批结果
- `evidence/stopwatch-sustained-results.json`：3 分钟持续输入结果
- `evidence/piano-tiles-native-upscaled.png`：确认末帧裁切的放大图

## 未覆盖项

- 未做真机验证。
- 未验证 SD 卡内容、网络云端账号、音频输出和长期运行。
- Cardputer-Adv User Demo 的启动按键未响应，仍需单独排查。
- Bruce LittleFS 和 AdvanceOS 整数除零未在本次记录中解决。
