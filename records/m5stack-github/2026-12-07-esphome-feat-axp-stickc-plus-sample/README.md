# ESPHome feat-axp StickC Plus AXP192 样例与首轮虚拟验证

- 日期：`2026-12-07`
- 结果：`PARTIAL`
- 工作类型：`report`
- 问题来源：`https://github.com/m5stack/esphome-yaml/pull/130#issuecomment-7404403798`
- 源码版本：`m5stack/esphome @ 3572bd643f878f66697fac75a12318a37d3cc2cf`（`feat-axp`）
- 环境：macOS 桌面主机；ESPHome `2026.11.2`（Python 3.13 venv）；ESP-IDF `5.5.6`；Device Service `stickc-plus` esp32sim profile（内部端点不公开）

## 结论

按维护者要求，在新的 `m5stack/esphome` `feat-axp` 分支上为 M5StickC Plus 写了一个 AXP192 样例，
并用新组件的 `output.rail` / `regulator.rails` 接口替代旧仓库的 `channel` 写法。样例在
ESPHome 2026.11.2 上 `esphome config` 与 `esphome compile` 均通过；合并镜像在本地
`stickc-plus` 虚拟设备上启动成功，串口显示 LDO2=3300 mV、LDO3=3000 mV，ST7789v2 输出
ESPHome 测试卡（135×240，非黑帧）。

结论覆盖到 `build`、`flash`、`device_response` 和虚拟设备的 `visual_or_physical` 层；
真机、按键/IR/红色 LED 的功能行为仍为 `NOT RUN`。

## 关键证据

- 构建：`esphome config` → `Configuration is valid!`；`esphome compile` → 成功，Total image size
  941,423 bytes，factory 合并镜像 1,007,072 bytes，Flash 占用 51.3%。
- 产物：factory 镜像 SHA256 `3450c5c2bef45d0a4918edb658f7f7467d2bcb013d81a5665c1c7def74cbc85d`；
  服务归一化后的 4 MiB flash 镜像 SHA256 `66ddff1e859ab3142230b2e7819293a1eb58200997af445dc3dca6abc07ef74b`。
- 虚拟设备：session `821b62f9d1974e02a6b56777e3710291`；串口 23,272 bytes；
  `[C][axp_base:125] LDO2: on, 3300 mV` / `LDO3: on, 3000 mV`；
  `[C][regulator:100] Boot on: YES`；`Setup display took 394ms`；帧 SHA256
  `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`。
- 对照：去掉 `always_on` 的构建 session `a4dfcdfa825d4dda99c2c92d7867a5c9` 仍显示同一测试卡，
  因为 esp32sim 的 AXP192 模型默认保持 LDO3 开启；因此该虚拟对照不能证明 `boot_on` 的必要性，
  只能作为“新 hub 不再在 setup 里关闭 LDO3”的旁证。

## 文件

- `report.md`：完整背景、迁移差异、执行过程和边界
- `run.json`：结构化记录
- `evidence/`：配置校验、构建摘要、串口摘要、帧、session/firmware 元数据
- `code/stickc-plus.yaml`：可重建样例

## 未覆盖项

- 真机 M5StickC Plus：冷启动时 LDO3 是否在 ST7789 初始化前上电、背光亮度、按键 GPIO37/39、
  IR GPIO9、红色 LED GPIO10 均未在硬件上验证。
- esp32sim 不建模 AXP192 冷启动轨默认值，所以虚拟运行无法重现“LDO3 未上电导致黑屏”的失败路径。
- 未提交 PR、未 push、未修改上游仓库；样例目前只存在于本记录。
