# 证据：skill 同步 PR !571 与知识库文档副本刷新（同日追加）

采集时间：2026-10-15T09:40Z 前后。

## 1. 推送与 PR 创建

用户同日追加指令：更新完 skill 后直接向原仓库提交 PR（只改 skill 相关文档，预期会被直接合并），并把更新后的文档复制到知识库文档目录。

提交前按仓库 `CLAUDE.md`（"Always include `-s` flag (Signed-off-by)"）重做提交，SHA 由 `30745425` 变为 `863deda5eb4225798c00209ffabc4bc520543ef6`，作者/签署身份 `m5agent <dev.bot@m5stack.com>`。

```
git push -u origin m5agent/knowledge-base-sync-20261015
   863deda5eb4225798c00209ffabc4bc520543ef6  refs/heads/m5agent/knowledge-base-sync-20261015
```

MR（`POST /projects/163/merge_requests`）：

| 字段 | 值 |
| --- | --- |
| iid | `!571` |
| 标题 | `docs: 同步 uiflow2-coder skill 文档（新增 Chain Pedal 等 12 篇）` |
| source → target | `m5agent/knowledge-base-sync-20261015` → `develop_m5things`（仓库默认分支） |
| state / draft | `opened` / `false` |
| has_conflicts / merge_status | `false` / `mergeable` |
| sha | `863deda5` |
| 合并选项 | `force_remove_source_branch=true`，`squash=false` |

改动集：18 个文件、+7398/−135，路径全部位于 `tools/knowledge-base/uiflow2-coder/`，未触碰 `m5stack/`、`examples/`、`docs/source/` 与生成脚本。

**未由我方合并**：`!571` 保持 `opened`，交由维护者处理。

## 2. 知识库文档目录刷新

目标目录：`nuxt-m5-docs/static/zh_CN/uiflow2-docs/`（`.gitignore` 忽略、本地维护，来源为 `uiflow2-coder` skill 的 `docs/`）。

```
rsync -a --delete <skill>/docs/ <nuxt-m5-docs>/static/zh_CN/uiflow2-docs/
diff -r <skill>/docs/ <nuxt-m5-docs>/static/zh_CN/uiflow2-docs/   # 无差异
```

结果：目录内容与 skill 文档**递归一致**，Markdown 368 篇（刷新前 367 篇）。`nuxt-m5-docs` 无 tracked 变更（该目录本就被忽略）。

刷新前状态已备份为 `skill-hub-backups/2026-10-15-uiflow2-docs-before-refresh.zip`（674763 字节），可在需要时回滚。

## 3. 刷新过程中发现的文档回退（重要）

刷新前该目录与 2026-09-22 的生效 skill 文档**逐字节一致**——那份文档是从已关闭的 MR `!563` 分支生成的，包含 9 份 `docs/source` 文档修复。`!563` 未合并，因此从 `develop_m5things` 重新生成后，有 22 篇文档与刷新前不同：

| 文件 | 旧行数 | 新行数 | + | − |
| --- | --- | --- | --- | --- |
| `base/dtu_lorawan_rui3.md` | 244 | 244 | 1 | 1 |
| `chain/chainbus.md` | 66 | 66 | 1 | 1 |
| `chain/key.md` | 283 | 218 | 21 | 86 |
| `chain/pedal.md` | 0 | 251 | 251 | 0（新增） |
| `controllers/sticks3.md` | 697 | 697 | 2 | 2 |
| `hardware/i2c.md` | 67 | 67 | 1 | 1 |
| `hardware/ir.md` | 167 | 167 | 2 | 2 |
| `hardware/mic.md` | 242 | 226 | 0 | 16 |
| `hardware/speaker.md` | 248 | 243 | 1 | 6 |
| `hat/servo8.md` | 85 | 85 | 1 | 1 |
| `m5ui/chart.md` | 527 | 526 | 10 | 11 |
| `m5ui/led.md` | 339 | 339 | 2 | 2 |
| `m5ui/roller.md` | 368 | 368 | 3 | 3 |
| `m5ui/scale.md` | 304 | 304 | 4 | 4 |
| `module/lorawan_rui3.md` | 191 | 191 | 1 | 1 |
| `module/lte.md` | 354 | 354 | 1 | 1 |
| `stamp/uwb.md` | 717 | 727 | 15 | 5（上游新增时间戳说明） |
| `system/wlan.ap.md` | 140 | 140 | 1 | 1 |
| `unit/op180.md` | 51 | 51 | 10 | 10 |
| `unit/op90.md` | 54 | 54 | 11 | 11 |
| `widgets/circle.md` | 94 | 94 | 6 | 6 |
| `widgets/image.md` | 86 | 77 | 5 | 14 |

其中内容回退的抽样核对：

- `hardware/mic.md`：新版本不再包含 `Mic.recordWavFile(path, rate, time, stereo)` 章节；全仓库（排除生成后的 skill 目录）检索 `recordWavFile` 无命中，说明该 API 在当前源码树上不存在。
- `widgets/image.md`：新版本构造签名为 `Widgets.Image(str: file, x, y, parent)`，丢失 `scale_x`/`scale_y` 参数与 `Image.setScale()` 章节，并重新出现 `Imgae` 拼写。
- `unit/op90.md` / `unit/op180.md`：新版本示例代码块整体去缩进，`def setup():` 后的语句与 `def` 同级；`docs/source/unit/op90.rst` 源头本身如此。
- `hardware/i2c.md`：新版本丢失「不同控制器引脚不同（StickS3 Grove SCL 10 / SDA 9，内部总线 SCL 48 / SDA 47）」提示；`docs/source/hardware/i2c.rst` 在当前分支无该段。

结论：这些差异源于 `!563` 未合并、其 `docs/source` 文档修复未进上游，而 skill 与知识库文档均由上游源码生成，因此重新生成会忠实复现上游当前的文档缺陷。已在工作记录中列出，未擅自改回。若需要，应另开一个只改 `docs/source` 的文档 PR 重新落地这些修复。
