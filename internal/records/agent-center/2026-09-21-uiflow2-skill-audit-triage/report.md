# UIFlow2 Skill 审计复核与上游分诊：完整报告

## 1. 任务背景

用户要求：

1. 查看 agent 中心刚跑完的两个 UIFlow 相关任务，汇总内容；
2. 有必要提交 issue 的问题提交 issue；
3. 能优化的 skill 仔细优化；
4. 其余建议汇总到 GitLab 工作日志；
5. **不要修改 UIFlow 的代码或文档**，留给正式维护者。

两个任务（均无仓库输入，`workflow_type=auto`）：

| 任务 | 设备 | 覆盖 | 自评 |
| --- | --- | --- | --- |
| `task-aae44601c2fc446a`（session `01a0c372-…`） | StopWatch（UIFlow2 v2.5.3，含 LVGL/M5UI） | `uiflow2-coder` 内置 356 篇文档所述 API 的真机全量调用 | `partial` |
| `task-216a5efd30e74ad4`（session `01a0c306-…`） | StickS3（本地重建 UIFlow2 v2.5.3 + UART REPL） | REPL 通道定位 + 21 项接口真机测试 + 传输链路 | `partial` |

## 2. 方法与边界

- **只读复核**：通过 agent 中心任务接口读取 `instruction`/`status`/`result`/`outcome`，并直接读取任务工作区里的
  原始报告与脚本；没有重跑真机、没有改动任务状态。
- **仓库侧复核**：把两个报告的每条上游结论映射到 `uiflow_micropython` 的具体文件行号，
  在 `d3277da2`（`develop_m5things`）与 `release/2.5.3` 上双向确认（`git show <tag>:<file>`）。
- **独立复跑**：对“文档代码块能不能编译”这一条，用仓库自己的 `tools/knowledge-base/uiflow2-coder/docs`
  （而不是本机 skill 副本）重新跑了一遍审计，确保缺陷在仓库里、不是本机副本的问题。
- **不修改被测对象**：未对 `uiflow_micropython` 做任何写操作；`~/Documents/uiflow_micropython` 工作区里
  只有既有的 submodule 与两块板 `mpconfigboard.h` 的本地改动（UART REPL 构建用，非本次产生）。

## 3. 两个任务的内容汇总

详见 `evidence/agent-center-task-outcomes.md`。要点：

- 任务 A 在 StopWatch 上把文档覆盖到的 API 基本跑了一遍：`m5ui` 28 个控件、`M5.Display/M5.Lcd` 38 个方法、
  `Widgets`、`Power`（只读）、`RTC`、`WDT`（真实复位）、`Speaker`/`Mic`/`audio`、`Imu`、按钮 API、21 个模块 import。
  得到 17 条文档缺陷（9 条致命）与 6 条调用链问题。
- 任务 B 先定位到「出厂 StickS3 的 REPL 在原生 USB-CDC、治具串口接 UART0」这一结构性阻塞，
  换 UART-REPL 固件后跑完 21 项：15 PASS / 2 PARTIAL / 1 FAIL / 3 未验证；确认 7 处实现与文档不一致。
- 两个任务的共同缺口：无 `device_node_id`（task_tools 设备工具全线 409）、工作记录发布环节识别不到
  任务工作区里已写好的记录、skill 优化补丁因 skill 目录只读没落盘。

## 4. 复核结论（哪些上游结论被仓库证据证实）

| # | 结论 | 仓库证据 | 判定 |
| --- | --- | --- | --- |
| 1 | `Speaker.setVolumePercentage` 文档与实现语义不一致 | `docs/source/hardware/speaker.rst:233-244`（0–100%）vs `m5stack/components/M5Unified/mpy_m5spk.cpp:285-301`（0.0–1.0，>1.0 钳到 1.0）；`getVolumePercentage()` 用 `volume / 255` 整数除法；仓库内示例普遍写比值（如 `examples/unit/miniscales/m5cores3_miniscales_calibrate_example.py:159` = 0.6） | 证实 |
| 2 | `drawString` 字体参数缺类型检查会整机重启 | `m5stack/components/M5Unified/mpy_m5gfx.cpp` 1187（另 221/291/298/323 同型），`ARG_font` 声明为 `MP_ARG_OBJ` | 证实（源码），真机复现见任务 B |
| 3 | `lv_utils` 在无 LVGL 的板卡上必然 import 失败 | `m5stack/libs/manifest_basic.py:12` 无条件 include；`m5stack/libs/lv_utils/__init__.py:5` `import lvgl as lv`；`m5stack/boards/M5STACK_StickS3/mpconfigboard.cmake:10` `MICROPY_PY_LVGL 0` | 证实 |
| 4 | 文档代码块存在可编译性缺陷 | 仓库生成文档 2303 个 python 块中 9 处 `SyntaxError`（清单见 `evidence/doc-codeblock-audit.txt`），源涉及 `docs/source/{m5ui/chart,unit/op90,unit/op180,hat/servo8}.rst` 与 `m5stack/libs/{m5ui/spinbox,module/lte,module/lorawan_rui3,base/dtu_lorawan_rui3,chain/chain}.py` | 证实 |
| 5 | 文档里的类名/路径/签名错误 | `m5stack/libs/m5ui/led.py:28` 写 `M5Led`（真类为 `M5LED`，`docs/source/m5ui/led.rst:3` 正确）；`m5stack/libs/m5ui/image.py:25` 写 `defalut.jpg`；`m5stack/libs/m5ui/scale.py:20,41` 写构造参数 `mode` 而 `:54` 为 `show_mode` | 证实 |
| 6 | 有实现、没文档 | `Mic.recordWavFile` 定义在 `m5stack/cmodules/m5unified/m5unified_mic.c:17,28`，`docs/source` 无对应条目；`hardware.RTC` 实现于 `m5stack/machine_rtc.c`，无 `docs/source/hardware/rtc.rst`，唯一用法是 StopWatch 示例 | 证实 |
| 7 | StopWatch 的 `rtc.init()` 示例参数顺序错误 | 示例 `examples/controllers/stopwatch/stopwatch_rtc_example.py:55` 传 `(2026, 5, 21, hour, minute, second, 339, 0)`；实现 `m5stack/machine_rtc.c` 读 `(year, month, day, weekday, hour, minute, second, usec)`（weekday 被忽略）；真机 `init((2026,9,21,10,30,0,0,0))` → `local_datetime()` = 2026-09-21 10:30:00 | 证实 |
| 8 | ADF `audio.Recorder/Player` 在 StickS3 上挂死 | 示例 `examples/controllers/sticks3/sticks3_audio_example.py:7-9,83-84` 与文档 `docs/source/controllers/sticks3.rst:132-138` 就是该流程；真机 3 次复现挂死+重启、录音文件未生成；同板 M5 音频栈正常 | 证实（真机来自任务 B） |
| 9 | StickS3 文档宣称支持 LVGL/M5UI 字体与固件不符 | `docs/source/controllers/sticks3.rst:24` vs `docs/source/m5ui/_overview.md`（9 款机型不含 StickS3）与 `MICROPY_PY_LVGL 0`；真机 `import m5ui`/`import lvgl` 均 `ImportError` | 证实 |
| 10 | 板级 UART REPL 先决条件 | `micropython/ports/esp32/uart.h:32-33` 默认 `!MICROPY_HW_USB_CDC && !MICROPY_HW_ESP_USB_SERIAL_JTAG`；`release/2.5.3` 里 21 个板显式写 `(0)`（含 StickS3、StopWatch、CoreS3…），仅 AtomS3 / Atom_EchoS3R 写 `(1)` 或注释 | 证实 |

**没有采纳／未复核的结论**（避免把推断写进上游）：

- 任务报告里的 `Power.getType()` 返回 `bool`、`getExtCurrent` 与电压同值等实现细节，未逐条在源码复核，
  未提交 issue。
- task_tools 409、`target.notes` 门禁、任务终态与自评不一致等属 agent 中心实现，未在源码层复核，
  只作为改进建议（第 6 节）。

## 5. 已执行的动作

### 5.1 skill 优化（`uiflow-code-test`）

在任务 B 生成的补丁基础上做质量修订后落盘，`SKILL.md` 189 → 267 行（+80/−2），
sha256 `e0a1cb15…642a` → `562281a8…7202`：

| 变更 | 说明 |
| --- | --- |
| REPL 通道门禁 | 按 `MICROPY_HW_ENABLE_UART_REPL` 判定板卡，并给出默认值推导与门禁失败时的正确处置（不要报设备故障、不要死循环重试） |
| 修正任务补丁的板卡事实 | 任务补丁把 AtomS3/AtomS3R 列为 0，实测为 1/注释；StickS3、StopWatch 为 0。改为可验证的表述（release/2.5.3：21 个板显式 0，仅 AtomS3、Atom_EchoS3R 为 1） |
| 分片尺寸 | 把 700 B 从“结论”降级为“一次实测样例”；写明同一台架上 StopWatch 在 >400 字符就丢字节、需要 ≤200 字符，要求每片自证 + 最终哈希 + 不通过就缩小 |
| `not_micropython` | 增加有界重试规则（3–6 次、间隔 1–2 s），并区分“应用占用控制台”和“通道门禁失败” |
| 固件直接证据 | notes 缺失/过期时，允许用 `read_flash(0x10000,160)` 应用描述符作为证据，并强调之后必须 `reset_target` |

校验与发布：`quick_validate.py` → `Skill is valid!`；Hub `POST /api/skills/upload` → HTTP 201；
`updateCount` 3→4、`size` 8143→14256、`updatedAt` 2026-09-21T10:45:07Z；重新下载后与本机目录递归 diff 一致。
发布前 Hub 上的 `SKILL.md` sha256 与本机旧副本完全相同（即上一次发布内容），覆盖不涉及他人改动。

### 5.2 上游 issue

提交 5 条（`m5stack/uiflow-micropython`，均 `OPEN`、无评论）：#110 音量语义、#111 字体参数崩溃、
#112 `lv_utils` 与 LVGL 耦合、#113 文档 9 处语法错误与类名/路径/签名错误、#114 ADF 音频挂死。
正文自带源码位置与实测数据，不含内网信息，也未引用本记录（本记录在内部层）。

### 5.3 未执行

- 未修改 `uiflow_micropython` 的任何代码或文档（按用户要求）。
- 未回复任何已有 issue/PR（含 #109），未创建 PR，未关闭 issue。
- 未重跑真机（依赖两个任务的既有真机证据）。

## 6. 其他建议（汇总）

### 面向 agent 中心

1. **硬件类任务创建时绑定 `device_node_id`**。两个任务都没绑定，`run_micropython_repl`/`read_device_power`/
   `read_serial_log`/`run_hardware_test`/`capture_device_image` 在到达审批前就返回 409，
   “设备写入必须经 task_tools”的护栏在硬件任务上实际不可达。
2. **工作记录发布环节要能识别任务工作区里的记录**。两次任务都写了 `records-to-publish/` 或独立报告，
   但发布环节返回 `ok=false / "任务没有待发布的工作记录"`，产物只能停在会被清理的工作区里。
3. **`result.codex.outcome.status=partial` 与任务终态 `succeeded` 应区分呈现**，否则控制台会把“有 2 项
   未完成”的任务显示成完全成功。
4. 设备侧：`read_flash`/`connect`/`flash` 之后自动 `reset_target`（或至少在响应里提示），否则设备会停在
   ROM 下载模式、屏幕全黑，容易被误判为硬件故障。

### 面向台架 / 固件构建

5. 原生 USB-CDC 控制台的板卡（StickS3、CoreS3、AtomS3U、Cardputer、PaperMono、StamPLC 等）需要
   USB-CDC 旁路，或者默认使用 UART-REPL 构建，否则 REPL 级验证永远不可用。
6. 刷机/配置变更后回写节点 notes（固件名/版本/日期/SHA256），让基于 notes 的门禁可用；
   更好的做法是改用 `read_flash` 应用描述符作为固件身份的直接证据。

### 面向 skill 维护

7. `uiflow2-coder` 的 `docs/` 是从仓库 `docs/source` + `m5stack/libs` docstring 生成的（`tools/knowledge-base/`），
   因此本次文档缺陷应在仓库侧修复（已提 #113），不要直接改 skill 里的生成文档。
8. `uiflow2-coder` 建议增加板级能力门禁（控制台通道、UI 栈、字体、按键数、总线引脚），数据可由
   `boards/*/mpconfigboard.{h,cmake}` 与 `manifest.py` 生成；这是 skill 侧的改动，未在本次执行。
9. `uiflow-code-test` 后续可考虑把「每片自证 + 最终哈希」固化成脚本模板，减少模型手写分片传输的机会。

## 6bis. 相关记录

- `../../m5agent-skills/2026-09-21-uiflow2-coder-skill-audit/`：任务 B 自带的完整审计记录（本轮从任务工作区导入，内容包括
  21 项真机测试表、REPL 通道与黑屏根因、6 份脱敏证据），避免只留在会被清理的任务工作区里。
- `../2026-09-21-sticks3-stopwatch-uart-repl-flash-and-repl-test/`：UART-REPL 固件烧录与串口 REPL 验证。

## 7. 影响面与回滚

- 影响面：本机 `~/.codex/skills/uiflow-code-test`（本地副本）与 Hub 上同名 skill；以及 5 条公开 issue。
  未影响设备状态（本次未操作设备），未影响 `uiflow_micropython` 仓库。
- 回滚：Hub 保留历史版本，可按上一版归档恢复；本地副本可从 Hub 重新下载旧版本（旧版 sha256 `e0a1cb15…642a`）。
  公开 issue 如需撤回由维护者处置，本次不关闭、不编辑。

## 8. 未覆盖项与风险

- 真机结论来自任务报告，本次未复跑；若要独立复核，需要占用设备并在 UART-REPL 构建上重跑（本次按用户
  “汇总/分诊”的要求未占用设备）。
- 上游是否采纳 5 条 issue 未知；#112、#113 属于工程性改动，建议维护者先加文档代码块 CI 再逐一修复。
- skill 本地副本需重启 Codex App 才生效，未验证加载后行为。
