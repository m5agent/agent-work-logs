# UIFlow2 双板复测结果回顾、文档修复与后续 issue 归档

- 日期：`2026-09-22`
- 结果：`PASS`（8 处文档/示例缺陷修复 + 重新生成文档 0 语法错误 + 已并入 MR）
  / `PARTIAL`（本轮新确认的 5 类行为与文档缺口只立项、未修）
- 工作类型：`code_change` + `hardware_test` + `report`
- 问题来源：内部任务（回顾 StickS3 / StopWatch 两块板的复测结果并分流处理）
- 源码版本：`m5stack-uiflow-2.0-project-group/uiflow_micropython @ 44e3786b`（本分支新增 `0391a91c`）
- 环境：Apple Silicon 工作站 + 内网硬件测试台架（端点已脱敏）+ M5Stack StickS3 / StopWatch（标识已脱敏）

## 结论

用户要求回顾 2026-09-22 两块板（StickS3、StopWatch）的全面复测结果，并“该立项的立项、能直接修的直接修并提 MR”。本记录：

1. 把两份复测报告的发现逐条对照当前仓库源码做了**再核对**，筛掉其中已经修复、或与当前
   `docs/source` 不符的条目（例如 `hardware/i2c` 的 StickS3 引脚说明与 `controllers/sticks3`
   的加速度单位在当前分支其实已修正）。
2. 对**由源码与真机双重确认**的 8 处文档/示例缺陷直接修复，并同步重新生成
   `tools/knowledge-base/uiflow2-coder/docs` 下受影响的 8 个 md；提交 `0391a91c` 与 `838c18a2` 已并入
   既有 MR `!563`（同一修复分支）；修复后的文档已同步到生效的 `uiflow2-coder` skill。
3. 对**不能只改文档就了结**的 5 类问题，在内网仓库新开 issue `#11`–`#15`。
4. 验证：重新生成的文档全量 Python 代码块 `compile()` 审计 → 2543 块、0 语法错误。

## 关键证据

- 构建或运行：无固件构建（本记录仅改文档与示例）；`python3 tools/knowledge-base/rst2md_en.py`
  重新生成文档成功。
- 产物或部署：无（不涉及固件烧录）。
- 实机或服务执行：本轮不新增实机操作，回顾对象是当日两份已在实机完成的复测报告。
- 日志、测量或协议：`evidence/doc-fix.diff`（本轮全部改动）、`evidence/doc-fix-stat.txt`、
  `evidence/followups.md`（新开 issue 清单）、`evidence/doc-block-audit.txt`（2543 块 0 错）。
- skill 同步：`python3 tools/knowledge-base/sync_uiflow2_skill.py --skill-dir ~/.codex/skills/uiflow2-coder --skip-copy-shell` → 367 篇 docs、质量计数器 0、repo/system skill 树逐字节一致。

## 文件

- `report.md`：完整报告（逐条分流结论、修复清单、新开 issue、未覆盖项）
- `run.json`：结构化记录
- `evidence/`：上述证据
- `patches/`：不适用（改动以分支提交 `0391a91c` 交付，`evidence/doc-fix.diff` 保留全文）
- `code/`：不适用

## 未覆盖项

- `#11`–`#15` 涉及的行为/实现修复（LVGL 初始化挂死、`m5ui` 缺失方法、`Power` 返回值、
  `hardware.RTC` 文档、支持表/引脚表与音频资源）本轮**只立项，未改代码**。
- 文档改动未做“重新构建固件 + 真机跑示例”的端到端复验；只做了文本与代码块语法级验证。
- 支持表、引脚表、LVGL 直连专章等属于新内容编写，本轮未产出。
