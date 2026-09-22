# M5Stack StopWatch · UIFlow2 接口与 LVGL 全量实测

- 日期：`2026-09-22`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`
- 问题来源：不适用（用户直接下达的复测任务；无公开 issue）
- 源码版本：不适用（被测对象是 UIFlow2 固件与 `uiflow2-coder` skill 文档，非 Git 仓库改动）
- 环境：M5Stack StopWatch（ESP32-S3R8）/ UIFlow2 v2.5.3 / MicroPython 1.27.0（构建日期 2026-09-22）/ LVGL 9.3.0 /
  468x468 16bpp 圆屏；测试经内部设备测试中心以 `repl_exec` 执行（端点不公开）

## 结论

固件与 skill 更新后完成了一轮覆盖面较广的真机复测：22 个 `M5.Lcd.FONTS` 字体 + 11 个 LVGL 字体、
显示与画布参数、m5ui 全部 28 个控件的细粒度参数、LVGL 9.3 直连（对象/样式/布局/动画/定时器/事件/组/控件/画布/色彩）、
以及 RTC/Power/IMU/扬声器/麦克风/按钮等硬件接口，均取得可复现的 stdout 证据。
同时发现 11 类问题，其中最关键的是“**未初始化 LVGL 就使用 `lv.*` 会导致设备静默挂死、需 reset 恢复**”，
以及 5 个文档承诺但真机缺失/未实现的方法、3 处参数个数或取值不一致。
验收层级为“声明的接口实测 + 明确列出未验证项”，报告部分达成；因无触摸屏、无外设接入、StopWatch 无引脚文档，
I2C/ADC/PWM/Unit、真实交互与联网等仍为 `NOT RUN`，故整体记为 `PARTIAL`。
本记录同时更正了上一轮报告中的两处误判（RTC `init()` 顺序、扬声器音量百分比）。

## 关键证据

- 构建或运行：无构建；脚本经设备测试中心 `repl_exec` 下发，测试代码见 `code/`（含分片上传器 `upl2.py`）
- 产物或部署：不适用（未刷写固件、未部署服务）
- 实机或服务执行：22 字体矩阵、显示参数、28 个 m5ui 控件、LVGL 直连面、硬件接口均返回 `*_DONE`
- 日志、测量或协议：`evidence/uiflow2-api-test-output-redacted.md`（已脱敏的 stdout 摘录与失败复现）
- 关键定量结论：`repl_exec` 单次载荷 >约 400 字符时字节静默丢失（500 字符 3/3 损坏；3000 字符实际收到 1703）

## 文件

- `report.md`：完整报告（含问题清单、更正、优化建议、未覆盖项）
- `run.json`：结构化记录
- `evidence/`：脱敏后的原始输出摘录
- `patches/`：无（本轮未修改任何代码仓库）
- `code/`：可重建的测试脚本与分片上传器

## 未覆盖项

物理按键/触摸交互（无执行机构，本板无触摸屏且 LVGL 无输入设备）；
I2C 扫描、Unit/HAT/Module 外设、ADC/PWM/Pin（无外设且 StopWatch 文档无引脚，拒绝猜测）；
camera/image/jpg/dl/code_scanner（文档声明仅 CoreS3，本板确实不可导入）；
真实联网与 BLE/ESP-NOW/MQTT 往返（未连接、无凭据、无对端）；
`Power` 输出类设置（本槽位经 Grove/5V 供电，切换有断电风险，需显式授权）；
长时间动画与内存压力 soak；LVGL 文件图片加载（复现为 0x0，未定位根因）。
