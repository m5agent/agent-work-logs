# Skill Hub 描述更新合并（2026-10-29）

Hub 上的 `uiflow2-coder` 在 2026-10-27T09:53:14Z 被更新，晚于本地 10-27 发布（09:12Z）。
下载比对后只有两个文件不同：

1. `SKILL.md`：新增 13 行 `M5.Lcd` 命名规则
   - `M5.Lcd` 绘图方法全部驼峰（`fillRect`/`drawRect`/`drawCircle`/`drawLine`/`drawString`/`setTextColor`/`setRotation`）；
   - 不要反向过度纠正 `m5ui` 的 `Label.set_text_color()` / `Image.draw_string()`；
   - 写显示代码前先读 `docs/hardware/display.md`；
   - 部署前 `grep -nE "M5\.Lcd\.(fill|draw|set)_[a-z]" main.py` 自查。

2. `docs/hardware/display.md`：在 Common Mistakes 增加两条对应说明。

## 合并方式

- `SKILL.md`：直接以 Hub 版本为壳，另加一条屏幕方向前置规则。
- `display.md`：属于生成文件，重新生成会丢失；因此把两条说明补进
  `docs/source/hardware/display.rst` 的 `Common Mistakes to Avoid`，使后续生成持续保留。
- 其余 Hub 文件与本地逐字节一致，无其它需要合并的内容。
