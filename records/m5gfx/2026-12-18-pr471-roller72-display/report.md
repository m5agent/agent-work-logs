# M5GFX #471 评审：M5Roller72 显示支持

## 背景

- 来源：https://github.com/m5stack/M5GFX/pull/471，作者 `zhenquan-yao`，英文标题
  *Add M5Roller72 display support*，OPEN，复核前 0 条评论、0 条 review。
- PR head `330dfd810bc5ba4a5b746b14d013a9e1753352e4`，base
  `d16677c06e7df8be426a2dbdce9a6b4487594276`（develop），22 文件、+770/-6。
- 关联配套 PR：https://github.com/m5stack/M5Unified/pull/469（head
  `e9651414ad8f41f61cc72b208dd16c757e467b58`）。
- 目标：只读复核新板卡 M5Roller72 在 M5GFX 中的登记、显示构造、自动检测、
  背光/电源时序与配套 M5Unified 引脚表一致性，按证据路径给出可发布结论。

## 结论

- 状态：`PARTIAL`（code-level verification + host-level tests 全部通过；实机与
  virtual-device validation NOT RUN）。复核开始时 PR 为 OPEN；作者于 2026-12-18
  10:22 UTC 关闭了 M5GFX #471 与配套 M5Unified #469，因此本记录不包含外部回复。
- 未发现阻塞问题。关键判断：
  1. **板卡 ID 与 catalog**：`src/lgfx/boards.hpp` 新增 `board_M5Roller72 = 37`，
     与 `m5stack/m5stack-board-id` 的 `37, roller72, ESP32-S3-MINI-1U-N8, 8MB` 一致。
     `extras/board_spec/boards/m5roller72.json` 声明 ST7789V2 135×240 无触摸、
     offset 52/40、rotation offset 1、invert、readable=false、8 MB flash、无 PSRAM；
     `targets.json` 的 `wiring_fields`、`desc_internal_i2c`、`reset`、`probe_pins` 与
     生成的 `wiring::roller72` / `specs::roller72` 一致。
  2. **显示构造**：`esp32s3_construct.inl:146-177` 创建三线 SPI 总线（SPI3_HOST，
     写 40 MHz、读 16 MHz，MISO -1）、`Panel_ST7789` 与 PWM 背光（GPIO7，256 Hz，
     channel 7，active-low，offset 16）。SDL 冒烟实测 `board=37 fixed=37`，rot
     0/2/4/6 为 240×135，rot 1/3/5/7 为 135×240；窗口标题 switch 与 SDL 几何分支
     包含 M5Roller72（`src/M5GFX.cpp:1177,1248-1254`）。
  3. **自动检测**：`esp32s3.inl` 中 `roller72_detector_t` 在 GPIO1/2 检查 0x40、
     0x41 ACK 与 0x68 BMI270 ID 0x24，`confirm()` 读取 0x40/0x41 配置寄存器
     （不校验厂商 ID，允许第二来源 INA226），随后拉高 GPIO45 并延时 10 ms 做
     ST7789V2 面板 ID 探测；面板不匹配时用 `restore_to_snapshot({45})` 恢复
     引脚，并保留 `family_identified` 以阻止后续家族继续探测共享引脚。
  4. **检测顺序**：`detector_order.json` 新增 `roller72_detector` 排在
     `atoms3_family_detector`（G21 = Roller72 Grove 5V 使能）与
     `cardputer_family_detector`（G33 = Roller72 25V 电机供电使能）之前；生成约束
     头文件与测试断言同步。生成表把 Roller72 放入 QFN56 列表，与模块封装一致。
  5. **背光上电保持**：`src/M5GFX.cpp:1074-1095` 在 S3 上对 Roller72 初始化前把
     `_brightness` 暂存并置 0；`Panel_Device::init()` 先执行 `_light->init(0)`
     以 active-low 关闭电平锁存引脚，`LGFX_Device::init_impl()` 以 0 亮度完成
     面板初始化与可选清屏，之后再延时 35 ms 并 `setBrightness(brightness)`。
     初始化失败路径恢复 `_brightness` 保存值。该逻辑路径与文档描述一致，实机
     时序未验证。
  6. **配套 M5Unified**：生成 `m5unified_pin_table/esp32s3.inl` 新增行与 PR #469
     的 `_pin_table_i2c_ex_in` 经 `compare-pintable` 编译对比通过（58 板、2900 值、
     4 target）；内部 I2C GPIO2/1、Grove Port A GPIO14/15 与文档及 catalog 一致。
  7. **文档与测试**：新增 `docs/M5Roller72.md`、README 设备列表、device README 索引、
     host 检测测试 `roller72_table()`（缺失器件、错误器件、第二来源 INA226、
     面板不匹配恢复 GPIO45、`family_identified` 语义）及清空 G45 状态断言；
     descriptor fixture 同步更新。

## 改动范围与影响面

- 仅新增板卡路径与生成数据；对既有板卡的影响限于 S3 `_init_adopted_panel` 新增的
  条件分支（`_board == board_M5Roller72` 时为真，其余板卡行为不变）与检测器顺序表
  多一个家族（`max_detector_families` 13→14）。
- 未修改既有板卡引脚/面板参数；未触及公共 API。

## 构建与运行环境

- 主机：macOS 26.5.1 arm64。
- Node v22.23.5（运行 `extras/board_spec` 的 `check`、`npm test`、
  `compare-pintable`、`verify`）。
- Apple clang 21.0.0（`test/board_detect/run.sh` 与 SDL 冒烟编译）。
- SDL2 2.32.72（host SDL 后端冒烟）。
- 配套 M5Unified 本地 checkout 位于 PR #469 head `e9651414…` 用于引脚表编译对比。

## 执行过程与证据

1. `node cli/spec.js check` → `check passed: 66 board(s), 93 resolved combination(s)`。
2. `npm test` → 238 tests，238 pass，0 fail，0 skipped。
3. `sh test/board_detect/run.sh` → `C++ test programs: 34 passed`；其中
   `pin_coverage_s3` 17 families / 1886 cases、`s3_families` 280765 cases、
   `s3: 32 full descriptions match`。
4. `node cli/verify.js` → Catalog check / Node tests / C++ host tests 全部 passed。
5. `node cli/spec.js compare-pintable --m5unified <PR469>` →
   `comparison passed: 58 board(s), 2900 value(s), 4 target(s)`。
6. SDL host 冒烟：编译 `code/sdl_roller72.cpp` 与 M5GFX SDL 源码，
   `SDL_VIDEODRIVER=dummy` 运行（`sdl_roller72.cpp` 设置
   `fixed_board = board_M5Roller72`）→ `board=37 fixed=37`，8 个旋转尺寸符合预期。
7. `npm run generate` 后 `git status --porcelain` 为空，生成物洁净。
8. GitHub CI（`gh pr checks 471`）：39/39 全部 pass，包括 Catalog、host、
   translation unit consistency 与 Arduino/IDF 多版本构建。
9. 设备服务实时列表：45 个 profile，均不含 `roller72`。

## 验证边界

- **Display/背光运行时 NOT RUN**：本机无 M5Roller72 实机，Device Service 亦无
  `roller72` profile，无法导入最小 sketch 采集串口与画面；因此虚拟设备验证与
  硬件验证均未执行。作者在 PR 正文声称已在 M5Roller72 实机配合 M5Unified 改动
  做显示 bring-up，本记录仅转述，不视为本机验证。
- **未覆盖**：真实屏幕方向/色彩/背光时序、GPIO45 上电与 I2C/SPI 面板 ID 实测、
  检测顺序在实机上的副作用、M5Unified 配套 PR 的深睡/充电/电量逻辑。
- **未复核 M5Unified 其他改动**：只验证了引脚表与 M5GFX 生成表一致，未深入评审
  `_roller72DeepSleep`、INA226 配置及按键逻辑。

## 风险与回滚

- 无上游修改、无 push、无关闭操作，仅只读评审与本地副本测试。
- 若需回滚：还原 `src/lgfx/boards.hpp`、`src/M5GFX.cpp`、
  `src/board_detect/m5/esp32s3*.inl`、生成头、catalog/targets/detector_order 与测试即可。
