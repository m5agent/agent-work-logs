# ESPHome StickC Plus LDO3 上电时序修复的虚拟设备 A/B 验证

## 背景

`m5stack/esphome-yaml#130` 为 AXP192 组件新增 M5StickC PLUS 示例。此前复核在
`8e9adc6` 上确认了供电轨映射（LDO2 = `LCD_BL_VCC` 背光，LDO3 = `LCD_LOGIC_VCC` 面板逻辑），
但 LDO3 的使能发生在 ST7789 初始化之后，导致面板在未上电状态下收到 init 序列、首帧全黑。

作者随后推送 `509fabb`，在 `esphome:` 下加入：

```yaml
on_boot:
  - priority: 899
    then:
      - output.turn_on: lcd_power
```

并称同时修正 README 的 DCDC1 描述与 PR 描述中的 DCDC3/DLDO2 笔误。本记录复核该提交。

## 结论

`PASS`（virtual-device validation）：`509fabb` 的 `on_boot` 使 LDO3 在 ST7789 init 之前
上电，虚拟设备首帧为测试卡；删除同一 `on_boot` 块的对照构建首帧全黑。LDO3 时序缺陷在
虚拟设备层被该修复消除。

## 被测输入

- PR head：`509fabb97c93cc8c4604d446758417a00c588bf8`
  （`fix(axp192): power StickC Plus display logic rail before ST7789 init`）
- 实际使用的 `axp192` 组件：`external_components: source: github://m5stack/esphome-yaml`
  在配置时解析到默认分支 `dc4217c7ef1d1a8fd7bb3600404ef1c3d5fe4006`（2026-12-04，
  本 PR 不含组件代码改动，因此与 PR head 的组件行为一致）
- 构建：ESPHome 2026.11.2 / ESP-IDF 5.5.6，`board: m5stick-c`，ESP32-PICO-D4

## 关键源码事实（code-level）

`components/axp192/axp192.cpp`（`dc4217c7`）：

- `AXP192Component::setup()` 中依次 `disableDC2(); enableDC3(); enableDLDO2();
  disableDLDO3();`，注释 `//DC1 is MCU supply`。即 LDO3 在 AXP192 组件 setup 阶段被关断，
  且组件不会重新打开它。
- 组件 setup 优先级为 `IO`（900）；ST7789V display setup 优先级为 `DATA`（600）。
  因此 AXP192 setup 一定先于 display setup 执行，中间的 priority 899 自动化正好落在两者之间。
- 该组件的 setup 没有调用 `enableDC1()` / `setDC1Voltage()`，只以注释标记 DC1 为 MCU 供电；
  README 新句 "DCDC1 supplies ESP32-PICO-D4 (handled automatically by the AXP192 component's
  own setup)" 的因果关系略强，准确说法是"setup 不触碰 DC1，DC1 由 AXP192 上电默认保持使能"。

## 执行与证据

### 主构建（509fabb 原样，仅 secret 外部化）

```bash
esphome config stickc-plus.example.yaml   # Configuration is valid!
esphome compile stickc-plus.example.yaml  # success
```

- factory 镜像 1,004,880 bytes，SHA256
  `e9d8d0f0a6a19819b5bf3bb6a4f524a6a9ad0ddeb41edbec3ef8bbe91dbece48`
- OTA 镜像 939,344 bytes
- Device Service 归一化 Flash 4,194,304 bytes，`firmware_id`
  `70d1dbb691d093a4955c983ac326bdef13a43cf848a27e6c2e0d3ba07b676159`
- 会话 `25746eb04d4f48bcb0af46f4926ff5bb`，`stickc-plus` / esp32sim，`running`

串口（`evidence/serial-summary.log`，ANSI 已剥离，MAC/SSID 已脱敏）：

```
[I][app:073]: Running through setup()
[I][axp192:127]: AXP192 PMU Init Success!
[C][axp192:1233]: DLD03 millivolt 3000, val 204 CC
[C][component:164]: Setup display took 395ms
[I][app:130]: setup() finished successfully!
[C][axp192:1269]: DLD02 millivolt 3300, val 252 FC
[C][axp192:1233]: DLD03 millivolt 3000, val 252 FC
```

即 `on_boot` 的 LDO3 写发生在 `Setup display took` 之前；末尾两行是 `restore_mode:
ALWAYS_ON` 的 light 在 `setup()` 之后的补写。

首帧：135×240 PNG，SHA256
`d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`，为 ESPHome 测试卡
（`evidence/frame-509fabb.png`）。

### 对照构建（仅删除 on_boot 块）

`code/on-boot-diff.patch` 是两份输入的唯一差异：删除 `on_boot` 块并把 node name 改为
`m5stickc-plus-ctl`（避免 mDNS 重名）。

- factory 镜像 1,004,608 bytes，SHA256
  `094f967c9d29ab0992a83bbfb7eab7c54b8d4f5e2ec5a522c0345ead5606f2d3`
- `firmware_id` `74affb768c178bfedc6b4c91092e8448812dc2b97a354512e0c11f9ce8565c2b`
- 会话 `b0e7976868c74ae08b5edb4f472e968b`，`running`

串口（`evidence/control-serial-summary.log`）：

```
[I][app:073]: Running through setup()
[I][axp192:127]: AXP192 PMU Init Success!
[C][component:164]: Setup display took 395ms
[I][app:130]: setup() finished successfully!
[C][axp192:1269]: DLD02 millivolt 3300, val 252 FC
[C][axp192:1233]: DLD03 millivolt 3000, val 252 FC
```

首帧：135×240 PNG，SHA256
`6137776e702c5b264abb6b213b709fd7ba3f40310d38d3e33d7f06be08cfc5c0`，全黑
（`evidence/control-frame-black.png`，174 bytes）。

两组唯一差异是 `on_boot` 块；显示初始化耗时相同（395 ms），串口其余设备树一致。首帧一黑
一正常，证明 `509fabb` 的修复直接改变了 panel logic 上电时序，而不是其他构建差异。

## 文档变更核对

- `components/axp192/README.md:252`：原句 "the AXP192 only powers the display" 已改为
  "DCDC1 supplies the ESP32-PICO-D4 ... LDO2 backlight ... LDO3 panel logic ... on_boot
  re-enables it early"，并说明 `AXP192::setup()` 关断 LDO3 的原因与修复方式；事实成立。
  唯一精度问题：`setup()` 并未"自动处理"DC1，而是不触碰（见上文 code-level）。
- PR 描述：Summary 已写明 backlight `DLDO2` / display logic `DLDO3` 与 priority 899 的
  `on_boot`，与 YAML 一致。

## 未覆盖项与风险

- 物理 StickC Plus：冷启动 LDO3 实际时序、面板/背光亮度、按键、IR、红色 LED `NOT RUN`
  （本机无实机；作者称已接实机并将回报）。
- 暖复位 / OTA 重启、深度睡眠唤醒后的时序 `NOT RUN`。
- Wi-Fi 未接入，串口中 `wifi` 处于扫描/重连；与显示供电无关。
- 虚拟设备对 AXP192→面板供电耦合的建模是行为级的，不能替代电气测量。

## 回滚

本记录只读复核，未修改任何上游仓库；无回滚动作。Device Service 会话已
`purge=0` 停止，保留元数据与最后帧。
