# uiflow2-coder skill 同步（2026-10-29）

- 基线：`develop_m5things` @ `209d6a98`
- 分支：`m5agent/knowledge-base-sync-20261029`
- 命令：`python3 tools/knowledge-base/sync_uiflow2_skill.py --skill-dir "$HOME/.codex/skills/uiflow2-coder"`

## 文档差异

```
before : 373 Markdown (22 directories)
after  : 376 Markdown (23 directories)
added  : controllers/cardputer-adv.md, controllers/corep4x.md, controllers/stampp4x.md
changed: hardware/display.md, hardware/speaker.md, stamp/uwb.md,
         unit/encoder4_motor_driver.md, unit/encoder_motor_driver.md
```

`SKILL.md` 230 行（同步前 213 行）：合并 Hub 的手写规则 + 新增屏幕方向前置规则；
`BEGIN_DOC_TREE` 与 `file_tree.txt` 同步刷新。

## 屏幕方向内容（来自上游 41a4619c）

- rotation `0/1/2/3` = 0°/90°/180°/270°，但不等于固定的横/竖屏；
- Core/Basic/Fire、Core2、CoreS3、StackChan 正常方向为 `0`（320×240），旧示例的 `1` 应改为 `0`；
- Cardputer / Cardputer Adv / DinMeter / Station 为 `0`（240×135）；CoreP4X 为 `0`（480×480）；
- M5UI/LVGL 在 `m5ui.init()` 之前设置 rotation；改后读 `M5.Lcd.width()/height()`，触摸屏验证四角。

## 校验

- 同步脚本：`Validated repo/system skill trees are byte-identical.`
- 19 项生成质量计数：全部 0
- 新增/修改文档的 65 个 Python 代码块 `compile()`：0 语法错误
- `quick_validate.py`：仓库副本与生效副本均 `Skill is valid!`
- `scripts/find_doc.sh` 保持 100755
