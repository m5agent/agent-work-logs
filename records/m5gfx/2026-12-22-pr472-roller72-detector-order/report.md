# M5GFX #472 评审：M5Roller72 detector 顺序调整

## 背景

- 来源：https://github.com/m5stack/M5GFX/pull/472，作者 `ainyan03`，英文标题
  *M5Roller72: order detector before Dial and DualKey and update doc*，OPEN，0 条评论、0 条 review。
- 前置：https://github.com/m5stack/M5GFX/pull/471（Add M5Roller72 display support）已合并，
  base `33fecf64ebaf1fbc3887e162f3626acbdb15e335`；PR head
  `79c9e8f905c200c5d9ec94289b57d5a529201ae6`，6 文件、+8/-11。
- 改动：`extras/board_spec/detector_order.json` 新增
  `roller72_detector before dial_detector` 与 `roller72_detector before dualkey_detector`；
  同步生成头与 2 个测试断言；删除 `docs/M5Roller72.md` 的 `Verification status` 段。

## 结论

- 状态：`PARTIAL`（host-level tests + code-level verification 通过；硬件与 virtual-device validation NOT RUN）。
- 未发现阻塞问题，改动方向与原因成立：
  1. `gpio_power_hold_board_ids.hpp` 含 `board_M5Dial`（ID 12），`detector_runner.inl`
     的选序规则中 hold 家族 rank 0/1 高于非 hold 家族 rank 2/3；因此即使 NVS hint 为
     `board_M5Roller72`，无约束时 `dial_detector` 仍先于 `roller72_detector` 执行。
  2. `dial_detector` 的 `confirm()` 走 `probe_spi_id`，使用 `desc_dial` 的
     cs=7、sclk=6、mosi=5、dc=4、rst=8；这些引脚在 Roller72 上分别是 active-low 背光、
     KEY3、KEY2、未用/未知和 RS485 RX，会误驱动外设。新约束把 Roller72 排在 Dial 与
     DualKey 之前，符合该文件对所有带屏 QFN56 家族的既有策略。
  3. 新增 `roller72_detector before dualkey_detector` 约束使带 DualKey NVS hint 时
     DualKey 也不会先探测其 G38/G39/G21/G17（与 Roller72 LCD CS/SCLK、Grove 5V 使能、
     充电使能重叠）。
  4. 生成头 `detector_order_constraints.hpp` 仅新增 `{37, 12}` 与 `{37, 147}` 两条边；
     `esp32s3_detector_order.hpp` 去掉注释后的声明集合与 base 完全一致（仅调序）。
  5. `docs/M5Roller72.md` 删除的 `Verification status` 段与 #471 正文
     “Tested detection, rotation, backlight and DMA on hardware” 矛盾；本记录只转述作者
     陈述，不视为本机硬件证据。

## 验证与证据

1. 主机门禁（base 与 head 各跑一次，结果一致）：
   - `node cli/spec.js check`：`check passed: 66 board(s), 93 resolved combination(s)`。
   - `npm test`：238 tests，233 pass，5 skipped，0 fail。
   - `sh test/board_detect/run.sh`：34 个 C++ 测试程序全部通过；`pin_coverage_s3` 17 families /
     1886 cases，`s3_families` 280765 cases。
2. 生成物洁净性：`npm run generate` 后 `git status --porcelain` 为空，已提交生成头与生成器输出一致。
3. 顺序复现 harness（`code/roller72_order.cpp`，复用仓库 host detect 桩）：
   - 以 Roller72 的 I2C 器件（0x40/0x41/0x68）和面板 ID 构造场景，`hint=board_M5Roller72`。
   - base：`board=37 dial_spi_probes=1 roller72_spi_probes=1 family_identified=1`
     （Dial probe 先执行并驱动 Dial 引脚）。
   - head：`board=37 dial_spi_probes=0 roller72_spi_probes=1 family_identified=1`
     （Roller72 先匹配，Dial probe 未执行）。
4. 虚拟设备检查：Device Service 当前 45 个 profile，无 `roller72`（存在 `dial`）。
   Dial profile 无法执行 Roller72 的检测顺序路径，因此 virtual-device validation 未使用。
5. 未执行硬件验证：无 Roller72 / Dial 实机；作者与维护者在 #471/#472 已请求硬件复验。

## 影响与风险

- 对 Dial 启动的影响：新约束让 `roller72_detector` 在 Dial 上先执行；其 signature 只对
  G1/G2 做 0x40/0x41/0x68 的 I2C ACK，任一缺失即返回 false，不会驱动 G4-G8 或 G38-G42/G45。
  G1/G2 在 Dial 上是 Port B 外部接口；若外接设备同时具备三个地址（且 0x68 返回 BMI270 ID
  0x24）才可能进入 confirm，属于代码级残余风险，需实机确认 Dial 识别不受影响。
- 对其他 QFN56 带屏板卡：Roller72 探测位置提前到 Dial 之前；host pin coverage 快照恢复用例全部通过。
- 回滚：还原 `detector_order.json`、2 个测试断言、2 个生成头与文档即可。

## 未覆盖项

- Roller72 / Dial 实机启动检测、背光/RS485 是否被误驱动：`NOT RUN`。
- 虚拟设备验证：`NOT RUN`（无 Roller72 profile）。
- `dualkey_detector` 在实机上的 pull 探测是否对 Roller72 有额外影响：仅代码级核对。
