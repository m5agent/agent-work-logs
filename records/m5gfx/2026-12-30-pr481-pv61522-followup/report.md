# M5GFX #481：PV61522 新评审意见的修复复核 报告

## 背景

- 来源：[m5stack/M5GFX#481](https://github.com/m5stack/M5GFX/pull/481)，新评论
  <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8182450151>
  （`ainyan03`，2026-12-29T10:28:36Z，英文）。评论指出两个行为问题
  （空裁剪窗口 `writePixels()` 死循环；窄 `h == 1` 后续行回退最近色）及四个次要问题/建议。
- 现象或需求：在只读、不修改上游的前提下，核对当前 head 是否已处理上述评论，并给出可复现证据。
- 目标：验证两个行为问题在旧 head `28f98e8` 是否可复现、在修复 head `e91cd1a` 是否修复；
  确认四个次要项的实现状态；按证据等级回复一条英文评论。

## 结论

- 状态：`PASS`（`host-level test` + `code-level verification`；硬件与虚拟设备 `NOT RUN`）。
- 根因或关键判断：`e91cd1a` 由 `WeiChangYuan` 于 2026-12-30 09:51:21 +0800 推送，晚于新评论。
  - 空窗口：`Panel_PV61522.inl:422-425` 在 `writePixels()` 入口检查窗口有效性与越界后返回，
    覆盖 `_xe < _xs` 和 unsigned `-1` 等裁剪结果。
  - 窄后续行：`fs_finish()` 对未完成尾行调用 `fs_process_row(_fs.y, false)`，`partial`
    分支按 `_fs.x` 实际宽度处理并清空误差缓冲、`scan_y = 0`（无上下邻接）；完整宽度分块
    仍走连续扩散路径。
  - 次要项：黑墨水惩罚注释更新（保留 `>=144` 满权重行为）；PSRAM 分配失败新增 `ESP_LOGW`；
    `Panel_PV61522.hpp` 增加 draw-time 模式绑定说明；`pv_fetch_chunk()` 增加 null/停滞
    `fp_skip` 保护。
- 改动范围：仅 `e91cd1a` 对 `Panel_PV61522.hpp`、`Panel_PV61522.inl`、
  `Panel_PV61522_dither.inl` 的 30 行新增/17 行删除。

## 证据

### 代码或配置

```text
e91cd1a fix(panel): handle empty windows and incomplete scanlines on PV61522
 Panel_PV61522.hpp        |  5 +++++
 Panel_PV61522.inl        | 29 ++++++++++++++++-------------
 Panel_PV61522_dither.inl | 13 +++++++++----
 3 files changed, 30 insertions(+), 17 deletions(-)
```

- `Panel_PV61522.inl:422-425`：空窗口/越界窗口提前返回。
- `Panel_PV61522.inl:167-190`：`fs_finish` / `fs_process_row` 未完成尾行按实际宽度扩散。
- `Panel_PV61522.inl:83-84`：PSRAM 回退 `ESP_LOGW`。
- `Panel_PV61522_dither.inl:50-52`：黑墨水权重注释；`:726-730`：`fp_skip` 空/未推进保护。
- `Panel_PV61522.hpp:12-16`：draw-time 模式绑定与各绘制路径说明。

### 执行

- 环境：macOS arm64；`g++`（Apple clang 21.0.0）`-std=c++11 -O2`。
- 命令（可重建，见 `code/run.sh`）：

```bash
./code/run.sh /path/to/M5GFX/checkout-at-e91cd1a all
./code/run.sh /path/to/M5GFX/checkout-at-28f98e8 empty   # 3 秒 timeout，预期挂死
./code/run.sh /path/to/M5GFX/checkout-at-28f98e8 narrow
./code/run.sh /path/to/M5GFX/checkout-at-e91cd1a narrow
```

- 结果：
  - `e91cd1a` 全量：490 checks / 0 failures（`evidence/host-fixed-all.txt`）。原 476 项回归
    全部保留，新增 14 项覆盖两个问题、PSRAM 日志与 `fp_skip` 保护。
  - `e91cd1a` 空窗口：`setWindow(1200,0,1199,15)` 与越界 `_xe = 65535` 均立即返回，
    缓冲区与哨兵值不变（旧 head 在第一个调用挂死，`timeout 3` 退出码 124）。
  - `e91cd1a` 窄后续行（quality/text/fast）：行 1 与单独绘制的 17 px 行完全一致，
    `diff_vs_nearest=2/1/1`，`diff_vs_standalone=0`，越界区域保持哨兵；旧 head
    `diff_vs_nearest=0/0/0`、`diff_vs_standalone=2/1/1`，6 failures。
  - 虚拟设备 profile 实时检查：45 个 profile，无 `papercolor-max` / PV61522 / 1200×1600；
    `papercolor` 为 400×600 E Ink Spectra 6，M5GFX 中走 `Panel_ED2208`，非本 PR 面板路径。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | PR CI 37/37 SUCCESS；host harness 编译通过 |
| host-level test | `PASS` | 实际 head 面板/抖动源码 + 最小 stub，490 checks / 0 failures |
| data_behavior | `PASS` | 空窗口不挂死且不写缓冲；窄尾行按实际宽度扩散且与独立行一致 |
| virtual-device validation | `NOT RUN` | 45 个 profile 无 PV61522 / 1200×1600 / papercolor-max；papercolor 走不同面板路径 |
| hardware validation | `NOT RUN` | 无 M5PaperColorMax / PV61522 实机 |

## 验证边界

- Host harness 用最小 stub 替换外设总线、FreeRTOS、PSRAM 分配器与 `pixelcopy_t`；面板与抖动
  源码逐字取自目标 commit。它验证 wire code、窗口边界和状态机，不等价于虚拟设备或实机验证。
- 标定调色板在真实电子纸上的颜色、刷新波形、温度读取与光学表现未验证。
- PR CI 快照最终为 37/37 `SUCCESS`，但不包含实机渲染效果。

## 风险与回滚

- 只读复核：未修改上游仓库、未 close PR、未 push 上游分支。
- 行为面：窄尾行现在按实际宽度扩散，与整图/连续流的尾部结果可能不同于旧实现的“最近色”
  回退；这是针对评审意见的预期修复，已有 host 对照覆盖。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8206709934>
