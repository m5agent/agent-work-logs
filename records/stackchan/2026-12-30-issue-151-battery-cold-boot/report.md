# StackChan Issue #151 电池冷启动点屏即灭 报告

## 背景

- 来源：https://github.com/m5stack/StackChan/issues/151
- 作者：`JP1RAP`（外部用户，2026-12-30T01:03:40Z 创建，OPEN，0 条评论）
- 现象：M5Stack StackChan（CoreS3）电池满电（70%/100%）按电源键无法冷启动，屏幕短暂亮起随即熄灭；
  插 USB 可正常启动，启动后拔掉 USB 仍可在电池下正常工作；屏幕下方复位键同样失败。
- 目标：判断是否已有处理、按证据优先级复核根因、用英文回复并只发一条评论。
- GitHub 回复：https://github.com/m5stack/StackChan/issues/151#issuecomment-8205670167

## 结论

- 状态：`REVIEW`（code-level verification）
- 关键判断：这是固件启动时序触发的问题，与电池电量耗尽无关。`firmware/main/hal/board/stackchan.cc`
  的 `Aw9523` 构造函数先写 `P1 = 0b10001111`（P1_7 = `BOOST_EN`），再写方向寄存器；
  `CONFIG_P1` 写入瞬间 `BOOST_EN` 等输出同时拉高，SY7088 升压对放空输出电容产生突入电流，
  电源轨被拉低导致整机在启动初期掉电。屏幕白光是 AXP2101 上电默认 DLDO1 背光，不是固件完成。
  公开 Zenn 调查以 NVS 面包屑定位到 `P1_7` 拉高瞬间，并通过 I2C 脉冲预充电使电池冷启动成功 3/3。
- 改动范围：无，只读分析并发布一条 GitHub 回复；未修改源码、未关闭 issue。

## 证据

### 代码或配置

当前公开 `main` @ `0ba4c6ba3aa3d910c2240466132fadfcd0b8a7f5`：

```text
firmware/main/hal/board/stackchan.cc:223  WriteReg(0x02, 0b00000111);  // P0
firmware/main/hal/board/stackchan.cc:224  WriteReg(0x03, 0b10001111);  // P1 (P1_7 = BOOST_EN)
firmware/main/hal/board/stackchan.cc:225  WriteReg(0x04, 0b00011000);  // CONFIG_P0
firmware/main/hal/board/stackchan.cc:226  WriteReg(0x05, 0b00001100);  // CONFIG_P1
firmware/main/hal/board/stackchan.cc:678-690  board constructor:
    InitializeI2c -> InitializeAxp2101 -> InitializePowerSaveTimer -> InitializeAw9523 -> ...
```

`Pmic` 构造函数（`stackchan.cc:97-119`）未改 AXP2101 `0x23`（DCDC 欠压关断）寄存器；v1.6.2 提交
`0808a479697b2ad8ce4d5edc3eba243ada8d39bc` 中 `Aw9523` 代码完全相同。

### 关联材料

- Zenn 调查（maruhana，2026-08-29，2026-11-21 更新）：
  https://zenn.dev/maruhana/articles/stackchan-battery-boot-debug
  - 用 NVS breadcrumb 先定位到 `InitializeAw9523()`，再拆成逐 bit 抬升后定位到 `P1_7`
    （对应 M5Unified 中的 `BOOST_EN`）拉高瞬间失败。
  - 预充电方案：`BOOST_EN` 以 30 ms 递减到 0.3 ms 的 off 间隔分 20 段脉冲后持续拉高，
    约 200 ms；电池单冷启动成功 3 次。
  - 文章评论区报告出厂固件 v1.5.1 也可复现；作者未自行在出厂固件上测试。
- `m5stack/M5Unified#381`（已合并，2026-09-30，merge commit `ec073a14398a548df5bc237e489f7da5d09f68da`）：
  为 `BUS_OUT_EN`（AW9523 P0_1）增加预充电脉冲，并在 `begin()` 关闭 AXP2101 DCDC1-5 欠压关断；
  该 PR 属于 M5Unified，StackChan 固件是 ESP-IDF 并自带 `Pmic`/`Aw9523` 类，不链接 M5Unified。

### 执行

- 环境：macOS；只读 GitHub API/raw 文件；本地 Device Service 能力查询；硬件测试中心只读 overview/nodes。
- 命令：
  - `gh api repos/m5stack/StackChan/issues/151` 与 `/comments`
  - `git clone --depth 1 ... github.com/m5stack/StackChan.git` 后 `nl -ba firmware/main/hal/board/stackchan.cc`
  - 读取 v1.6.2 提交 raw `firmware/main/hal/board/stackchan.cc` 与 `CMakeLists.txt`
  - `gh pr view/diff 381 -R m5stack/M5Unified`
  - 查询本机 Device Service `/api/v1/devices` 的 `stackchan` profile
  - 查询硬件测试中心 overview/nodes
- 结果：
  - issue OPEN、0 评论、无 m5agent 或组织成员回复，需要处理。
  - 当前 `main` 与 v1.6.2 源码均保留 `Aw9523` 同序写法；未发现 SKU/原理图层面的额外修复。
  - 虚拟设备 `stackchan` profile 存在（esp32sim、m5stack-stackchan、320×240、display/touch/network），
    但 `STACKCHAN_UNIFIED_QOM` 固定 `vbat-mv=4000`、`vin-mv=5000`、`charging=True`，
    且无 SY7088 BOOST_EN 突入电流/电池内阻/PMIC 欠压解锁模型。
  - 硬件测试中心 5 个节点（4 在线：matrix、corep4、sticks3、stopwatch；1 离线未分配），
    无 StackChan/K151 目标节点。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 未构建固件 |
| flash | NOT RUN | 无实机/未烧录 |
| transport | NOT RUN | 无实机串口 |
| device_response | NOT RUN | 无实机/虚拟设备无法建模电源路径 |
| data_behavior | NOT RUN | 无实机电源测量 |
| visual_or_physical | NOT RUN | 未实测屏幕/电池供电 |
| review | PASS | 源码、PR、公开调查与设备能力均已核对 |
| delivery | PASS | 已发布单条英文回复；issue 保持 OPEN；记录推送双远端 |

## 验证边界

- 硬件 `NOT RUN`：无 StackChan K151 实机，无法示波器测 VBAT/VSYS 跌落或做预充电实机验证。
- 虚拟设备 `NOT RUN`：模型不表达该电源路径故障，且默认供电稳定，运行固件不会复现掉电。
- 未修改/构建固件，未验证具体发布固件版本。
- 无法确认 M5Stack 内部是否已排期修复；官方替换电池料号/更换流程未提供。

## 风险与回滚

- 只读分析，无代码改动、无设备操作、无不可逆操作。
- GitHub 只发布一条英文评论，不关闭 issue、不 push 到目标仓库。
