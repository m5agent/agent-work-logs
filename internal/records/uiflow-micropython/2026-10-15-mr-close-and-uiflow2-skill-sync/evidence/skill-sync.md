# 证据：文档生成、skill 同步与校验

采集时间：2026-10-15（UTC+8 下午）。同步工作树：`~/Documents/agent-workspace/uiflow-kb-sync-20261015`（`m5agent/knowledge-base-sync-20261015` @ `30745425`，基线 `origin/develop_m5things` @ `1875a7cf`）。

## 1. 拉取

```
git fetch origin --prune
   d3277da2..1875a7cf  develop_m5things -> origin/develop_m5things
```

主检出本地分支 `develop_m5things` 随后快进到 `1875a7cf`（未切分支，台架改动未受影响）。

## 2. 文档相关改动范围（d3277da2..1875a7cf）

| 范围 | 文件数 | 代表项 |
| --- | --- | --- |
| `docs/source` | 6 | `chain/pedal.rst`（新增）、`chain/index.rst`、`chain/key.rst`、`stamp/uwb.rst`、`refs/chain.pedal.ref`、`refs/widgets.image.ref` |
| `examples` | 4 | `chain/pedal/chain_pedal_core2_example.{py,m5f2}`、`hardware/lora/nesso_n1_receiver_example.{py,m5f2}` |
| `m5stack/libs` | 9 | `chain/{base,key,pedal,__init__,manifest}.py`、`m5ui/{image,spinbox}.py`、`hardware/ir.py`、`stamp/uwb.py`、`base/dtu_nbiot2_v11.py` |
| `tools/knowledge-base` | 1 | 上游 `uiflow2-coder/docs/stamp/uwb.md` |

上游提交作者均为 `luoweiyuan`，时间跨度 2026-09-23 ~ 2026-09-30。

## 3. 同步脚本

```
python3 tools/knowledge-base/sync_uiflow2_skill.py --skill-dir "$HOME/.codex/skills/uiflow2-coder"
```

关键输出：

```
Copying current skill shell: ~/.codex/skills/uiflow2-coder -> <worktree>/tools/knowledge-base/uiflow2-coder
Synced 4 curated complex example(s) into the repo skill.
+ python3 tools/knowledge-base/rst2md_en.py --dst <tmp>/uiflow2-docs-*/docs
Syncing generated docs into: <repo copy>/docs
Syncing generated docs into: ~/.codex/skills/uiflow2-coder/docs
Copying repo skill to system skill: <repo copy> -> ~/.codex/skills/uiflow2-coder
Validated <repo copy>: 368 markdown files, 22 directories
Validated ~/.codex/skills/uiflow2-coder: 368 markdown files, 22 directories
Validated repo/system skill trees are byte-identical.
```

同为 0 命中（两侧各 19 项）的质量计数：`rst_directive_comments`、`failed_find`、`raw_param_fields`、`raw_return_fields`、`raw_rtype_fields`、`raw_code_block_directives`、`raw_rst_explicit_links`、`raw_rst_method_roles`、`raw_rst_class_roles`、`raw_rst_reference_roles`、`visual_code_block_labels`、`visual_code_block_upper_labels`、`micropython_code_block_labels`、`micropython_code_block_alt_labels`、`visual_example_labels`、`visual_example_upper_labels`、`visual_example_headings`、`visual_standalone_labels`、`visual_project_files`。

## 4. 独立校验

| 检查 | 命令 | 结果 |
| --- | --- | --- |
| 脚本语法 | `python3 -m py_compile tools/knowledge-base/{rst2md_en,generate_tree,sync_uiflow2_skill}.py` | 通过 |
| 空白/行尾 | `git diff --check -- tools/knowledge-base` | 通过 |
| 可执行位 | `git diff --summary` 无 `mode change`；`find_doc.sh` 两侧均 `100755` | 通过 |
| 技能结构 | `quick_validate.py <repo copy>` / `<effective copy>` | 均输出 `Skill is valid!` |
| 编码 | 377 个文本文件 `utf-8` 严格解码 | 0 失败 |
| 替换字符 | 搜索 `U+FFFD` | 0 命中 |
| 本机路径残留 | 搜索 `/Users/m5agent`、`C:\Users`、`D:\git` | 0 命中 |
| 双副本一致 | `diff -r <repo copy> <effective copy>` | 无差异 |
| 文档数 | `find docs -name '*.md' | wc -l` | 368（同步前 367） |

## 5. 仓库副本改动

```
 M tools/knowledge-base/uiflow2-coder/SKILL.md
 M tools/knowledge-base/uiflow2-coder/docs/chain/key.md
 M tools/knowledge-base/uiflow2-coder/docs/m5ui/image.md
 M tools/knowledge-base/uiflow2-coder/docs/m5ui/spinbox.md
 M tools/knowledge-base/uiflow2-coder/docs/stamp/uwb.md
 M tools/knowledge-base/uiflow2-coder/file_tree.txt
?? docs/chain/pedal.md, docs/chain/servos8_v2.md, docs/module/lora1262.md,
   docs/stamp/{cam0308,f12,lora1262,stp2}.md,
   docs/unit/{bmm350,dof6,dof9,dof10,servos8_v2}.md
```

生成结果优于上游仓库副本的两处：`docs/m5ui/image.md` 由 `defalut.jpg` 修正为 `default.jpg`；`docs/m5ui/spinbox.md` 修正事件处理函数示例缩进。`docs/chain/key.md` 按新的 `ChainDevice` 基类重排了方法顺序（`set_rgb_color`/`get_rgb_color` 前移到按钮状态之前）。

提交：`30745425 docs(knowledge-base): regenerate uiflow2-coder skill from develop_m5things 1875a7cf`（本地分支，未推送）。

## 6. 相关上游提交（只读观察）

| commit | 主题 | 关联 issue |
| --- | --- | --- |
| `87bba227` | M5Unified: Fix Speaker percentage conversion | #6 |
| `1c6398ed` | m5ui: Fix Spinbox step and decimal conversion | m5ui 文档面 |
| `141d9a9d` | m5ui: Preserve float image scaling | m5ui 文档面 |
| `90a13b19` | adf: Release VFS state after failed opens | #10 |
| `5b860fa8` | adf: Normalize local AudioPlayer URI forms | #10 |
| `b2c18c4a` | M5Unified: Harden widget and GFX font loading | #7 同域 |
| `b6a617af` | boards: Harden StickS3 and StopWatch codec lifecycle | #10 |
| `e9c0d678` | boards: Restore lv_utils manifests | #8 |
| `0d72596f` | fix: Complete UWB timestamp docs and font type declaration | 文档面 |

`e9c0d678` 只给两块板卡加回 `lv_utils/manifest.py`：`M5STACK_Fire`（`mpconfigboard.h` 引入 `mpconfiglvgl.h`）与 `M5STACK_Unit_PoEP4`（`mpconfigboard.cmake` 设 `MICROPY_PY_LVGL 1`）。88 个板卡目录中仅此两块冻结 `lv_utils`，均为启用 LVGL 的板卡；未观察到 `lv_utils` 被冻结到无 LVGL 板卡。
