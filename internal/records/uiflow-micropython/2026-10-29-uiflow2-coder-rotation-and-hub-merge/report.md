# uiflow2-coder skill 更新报告（2026-10-29）

## 1. 背景

用户要求：拉取最新 UIFlow 仓库后更新 skill，重点是屏幕方向相关调整；同时 Skill Hub 上有描述更新，需要一并合并。

执行前状态：

- 10-27 的 skill 同步 MR !578 已合并（`d9ff36cb`），仓库/本机/Hub 三份一致（373 篇）。
- Hub 在 10-27 09:53Z 又更新过一次，与本地有 2 个文件差异（`SKILL.md` 与 `docs/hardware/display.md`）。
- 最新 `develop_m5things` 到 `209d6a98`，其中 `41a4619c` 新增了屏幕方向说明并调整了大量示例的 rotation。

## 2. 合并策略

| 内容 | 来源 | 处理 |
| --- | --- | --- |
| `SKILL.md` 手写规则 | Skill Hub 较新版本 | 直接作为新壳，并加一条屏幕方向前置规则 |
| `docs/hardware/display.md` 的驼峰说明 | Skill Hub | 回写 `docs/source/hardware/display.rst`，避免重新生成丢失 |
| 其余 `docs/` | 仓库 `docs/source` + `m5stack/libs` | 重新生成（含 Screen Rotation） |
| 精选示例 / 文件树 | 仓库 | 脚本同步 |

## 3. 屏幕方向要点

- rotation `0/1/2/3` 表示 0°/90°/180°/270°，但并不等价于固定的横屏/竖屏，取决于板卡与 M5GFX 版本。
- Core/Basic/Fire、Core2、CoreS3、StackChan 的正常方向是 `0`（320×240）；旧示例中用于正常横屏的
  `Widgets.setRotation(1)` 应改为 `0`。
- Cardputer / Cardputer Adv / DinMeter / Station 为 `0`（240×135）；CoreP4X 为 `0`（480×480，四向同尺寸）。
- M5UI/LVGL 要在 `m5ui.init()` 之前设置 rotation；改后读 `M5.Lcd.width()/height()`，触摸屏再验证四角。

## 4. 同步与校验

- 文档 373 → 376 篇（新增 3 篇控制器文档），23 个目录。
- 修改：`display.md`、`speaker.md`、`stamp/uwb.md`、`unit/encoder*.md`、`SKILL.md`、`file_tree.txt`。
- 同步脚本自检 `Validated repo/system skill trees are byte-identical.`；19 项质量计数全 0。
- 新增/修改文档 65 个 Python 代码块 `compile()` 0 错误；两侧 `quick_validate.py` 通过。
- `find_doc.sh` 保持 100755；PowerShell 脚本保持 LF。

## 5. 交付

- Git：`35cf04b4`（docs/source 两行补充）、`b9e1016f`（skill 文档同步），分支已推送。
- MR：**!583**，11 个文件，`opened` / `mergeable`，未自行合并。
- Skill Hub：`fileCount 382 → 385`、`size 2456320 → 2555425`、`updatedAt 2026-10-29T05:42:29Z`；
  `SKILL.md` sha256 `03f37afd…13efe1`，回读一致。
- nuxt-m5-docs：备份 688135 B/396 文件后刷新为 376 篇，`diff -rq` 一致。

## 6. 边界

- rotation 默认值的实机行为未验证；本次是文档与 skill 同步，行为变更来自上游提交。
- 本机 skill 需重启 Codex App 后生效。
- 其他上游文档缺陷未在本轮修复。
