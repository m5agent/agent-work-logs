# M5GFX #471 M5Roller72 显示支持复核

- 日期：`2026-12-18`
- 结果：`PARTIAL`（code-level verification + host-level tests；无 Roller72 实机或虚拟设备 profile，运行时显示/背光 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/471（作者 `zhenquan-yao`，英文，复核开始时 OPEN、0 条评论；作者于 2026-12-18 10:22 UTC 关闭本 PR 与配套 M5Unified #469）
- 源码版本：PR head `m5stack/M5GFX @ 330dfd810bc5ba4a5b746b14d013a9e1753352e4`，base `d16677c06e7df8be426a2dbdce9a6b4487594276`
- 关联：配套 https://github.com/m5stack/M5Unified/pull/469（head `e9651414ad8f41f61cc72b208dd16c757e467b58`）；官方 board ID 37 `roller72`（ESP32-S3-MINI-1U-N8，8 MB flash）
- 环境：macOS arm64；Node v22.23.5；Apple clang 21；SDL2 2.32.72；本机 Device Service 现有 45 个设备 profile，无 Roller72 profile

## 结论

改动与 PR 描述一致，未发现阻塞问题：

1. **板卡登记与生成物**：`board_M5Roller72 = 37` 与官方 board ID 表一致；新增 `m5roller72` catalog、target 配置、生成 wiring/specs/detector order、descriptor fixture 与文档；`generate` 后工作区洁净，`check` 通过（66 板、93 组合）。
2. **显示与构造**：ST7789V2 135×240、offset 52/40、rotation offset 1、invert、readable=false、三线 SPI；`construct_roller72` 使用 `Panel_ST7789` 与 PWM 背光（GPIO7，active-low，256 Hz，channel 7，offset 16）；`setRotation` 逻辑在 SDL 冒烟中实测 rot 0/2/4/6 为 240×135、rot 1/3/5/7 为 135×240。
3. **自动检测**：`roller72_detector_t` 在内部 I2C GPIO1/2 上校验 0x40/0x41 配置可读且 BMI270 ID 为 0x24，然后上电 GPIO45、延时 10 ms 并做 ST7789V2 面板 ID 门控；失败时恢复 GPIO45 快照，成功置 `family_identified`。S3 家族 host 测试覆盖缺失器件、错误器件、第二来源 INA226 与面板不匹配恢复共 280765 例。
4. **检测顺序**：在 `atoms3_family_detector`（G21 为 Roller72 Grove 5V 使能）和 `cardputer_family_detector`（G33 为 25V 电机供电使能）之前探测；生成的 `detector_order_constraints.hpp`、`esp32s3_detector_order.hpp` 与测试断言一致。
5. **背光保持**：`_init_adopted_panel` 初始化前把 `_brightness` 置 0；`Panel_Device::init()` 先调用 `_light->init(0)` 锁存 active-low 关闭电平，`LGFX_Device::init_impl()` 以 0 亮度完成清屏后，延时 35 ms 再恢复请求亮度。失败路径恢复成员亮度值。
6. **配套仓库一致性**：M5Unified 引脚表与生成表编译对比通过（58 板、2900 值、4 target）；内部 I2C 端口与 GPIO、Grove Port A GPIO14/15 与文档/catalog 一致。

## 关键证据

- 主机门禁：`node cli/spec.js check` 通过；`npm test` 238/238；`sh test/board_detect/run.sh` 34/34；`compare-pintable --m5unified <PR469 checkout>` 通过；`node cli/verify.js` 三项全通过。
- SDL 桌面冒烟（host-level）：以 `fixed_board=board_M5Roller72` 编译运行 M5GFX SDL 后端，输出 `board=37 fixed=37` 与全部 8 个旋转尺寸；窗口标题路径源码核对为 `M5Roller72`。
- CI：PR 当前 39 项检查全部通过（Catalog、host C++、translation unit consistency、Arduino/IDF 多版本构建）。
- 源码位置：`src/board_detect/m5/esp32s3.inl:131-157,1027-1072`、`src/board_detect/m5/esp32s3_construct.inl:146-177`、`src/M5GFX.cpp:1074-1095,1177,1248-1254`、`extras/board_spec/boards/m5roller72.json`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR diff、CI 状态、检查与测试输出、SDL 冒烟输出、环境与源码摘录
- `code/`：SDL 冒烟最小程序 `sdl_roller72.cpp`

## 未覆盖项

- 条目已在复核期间关闭：未发布外部回复（关闭后曾误发的自身评论已撤回，当前 0 条评论）。

- 实机显示方向、色彩、背光时序与 GPIO45 上电：本机无 Roller72 实机，`NOT RUN`；PR 正文声称已在 M5Roller72 实机做显示 bring-up，仅引用作者陈述。
- 虚拟设备验证：本机 Device Service 当前 45 个 profile 中没有 `roller72` profile，无法导入最小 sketch 复现；`NOT RUN`。
- M5Unified 配套 PR 的休眠/电量/INA226 行为：仅核对了引脚表一致性，未复核其深睡恢复、充电与电量逻辑。
