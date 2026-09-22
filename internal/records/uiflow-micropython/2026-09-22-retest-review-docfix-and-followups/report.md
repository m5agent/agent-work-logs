# UIFlow2 双板复测结果回顾、文档修复与后续 issue 报告

## 1. 任务背景

2026-09-22 已完成两轮针对两块实机的 UIFlow2 全面复测（固件与 `uiflow2-coder` skill 更新后）：

| 记录 | 设备 | 结论 |
| --- | --- | --- |
| `internal/records/uiflow2-skills/2026-09-22-sticks3-api-deep-test` | StickS3 | `PARTIAL` |
| `internal/records/m5stack-stopwatch/2026-09-22-uiflow2-lvgl-api-verification` | StopWatch | `PARTIAL` |

用户要求：回顾这两份结果，**该立项的立项、能直接修的直接修并提 MR**，最后给出反馈报告。
本记录是这次回顾与分流的结果。

## 2. 分流方法与边界

1. 两份复测报告里的每一条“缺陷”，都回到**当前分支（`44e3786b`）的 `docs/source` 与绑定源码**
   再核对一次；
2. 只把“文档与实现不一致、且修文档即可正确”的项目纳入本轮直接修复；
3. 涉及绑定行为、缺失实现、需要新写内容的项目一律立项，不在本轮夹带；
4. 修复只动 `docs/source`、`examples/` 与生成产物，**不动**任何板级 `mpconfigboard.h`
   等台架专用改动（那部分不进 MR）。

### 2.1 复核时发现的报告偏差（如实保留）

StickS3 报告的“上轮缺陷回归验证”表把以下四项标为“仍未修正”，但对照当前 `docs/source` 后只有
其中一项成立：

| 报告写法 | 复核结果 |
| --- | --- |
| `hardware/i2c.md` S3 引脚示例未修正 | **不成立**：当前 `hardware/i2c.rst` 已写明 “StickS3 uses Grove SCL 10 / SDA 9 and its internal bus is SCL 48 / SDA 47”。仅示例代码块仍用通用引脚 `Pin(1)/Pin(2)`，属可再优化项 |
| `sticks3.md` 加速度单位未修正 | **不成立**：`controllers/sticks3.rst` 已写 “acceleration values in g” |
| `hardware/ir.md` 回调示例未修正 | **成立**：文档写 `cb(data, addr)`，实现调用 `cb(data, addr, ctrl)`，已在本轮修复 |
| `unit/ncir2.md` 缺括号 | 未在本轮定位到具体行，暂不处理（保留为待办） |

其余“新发现”条目（`widgets/image`、`widgets/circle`、`system/wlan.ap`、`controllers/sticks3` 音频）
在源码层面均可复现，构成第 3 节的修复清单。

## 3. 本轮直接修复（提交 `0391a91c`，并入 MR `!563`）

| # | 文件 | 缺陷 | 修复依据 |
| --- | --- | --- | --- |
| 1 | `docs/source/widgets/image.rst` | 构造签名写成 `Widgets.Image(str: file, x, y, parent)`；`setImage` 形参写成 `file`；`setScale` 无文档 | `m5stack/components/M5Unified/mpy_m5widgets.cpp` 中 `m5widgets_image_make_new` 的 `allowed_args` 为 `img, x, y, scale_x, scale_y, parent`；成员表含 `setScale` |
| 2 | `docs/source/widgets/circle.rst` | 构造/`setColor` 参数写 `fg_color`/`bg_color` | `m5widgets_circle_make_new` / `m5widgets_circle_setColor` 的形参是 `color` / `fill_c`；`examples/widgets/circle/circle_core2_example.py` 亦如此 |
| 3 | `docs/source/hardware/ir.rst` | `IR.rx_cb` 回调签名写成 `cb(data, addr)` | `m5stack/libs/hardware/ir.py` 的适配层以 `self._user_callback(cmd_8, addr_8, ctrl)` 调用（`ctrl`：0 新按键 / -1 重复） |
| 4 | `docs/source/m5ui/roller.rst` | 方法 `event(callback, event, user_data=None)` 真机不存在 | `M5Roller(lv.roller)` 无 `event`；LVGL 侧方法为 `add_event_cb`，文档改为 `add_event_cb(handler, event, user_data=None)` 并修正示例 |
| 5 | `docs/source/m5ui/chart.rst` | `hide_series(series)` 参数不全 | 底层 `lv.chart` 对应接口需要 `(series, hidden)`，补上 `hidden` 并修正示例 |
| 6 | `docs/source/m5ui/scale.rst` | 把 `lv.scale.MODE.ROUND_INNER` 列为可用 `show_mode` | `m5stack/libs/m5ui/scale.py` 的 `_positions` 映射表没有该键，传入会 `KeyError(8)`；从列表移除并注明不支持 |
| 7 | `examples/system/wlan_ap/wlan_ap_cores3_example.py` | 先 `config()` 后 `active(True)` | 未激活时 `config()` 报 `OSError: Wifi Invalid Mode`（StickS3 实测）；改为先 `active(True)` |
| 8 | `docs/source/hardware/speaker.rst` | `setVolumePercentage` 只写 “0%–100%” | 实机确认 setter 同时接受 `0.0–1.0` 比值与 `1–100` 百分比，`getVolumePercentage()` 返回 0–100；补写双语义 |

生成产物：同步重新生成了 `tools/knowledge-base/uiflow2-coder/docs` 下受影响的 8 个 md。

**验证（`PARTIAL`）**：`python3 tools/knowledge-base/rst2md_en.py` 重新生成全部文档，随后对生成的
Markdown 做全量 Python 代码块 `compile()` 审计 → **2543 块、0 语法错误**（与修复前基线一致，未引入
新的语法问题）。本轮**未**重新构建固件或真机运行示例，因此只到文本/语法层。

## 4. 本轮立项（内网 issue）

对“不能只改文档就了结”的项目新开 issue，按问题域归并，避免碎片化：

| Issue | 标题要点 | 为何不直接修 |
| --- | --- | --- |
| `#11` | 未初始化 `m5ui.init()` 直接使用 `lv.*` 会**静默挂死**设备（需复位恢复） | 既涉及文档前置条件，也涉及失败模式应由绑定改为显式报错/自动初始化，属行为改动，需固件复验 |
| `#12` | `m5ui` 文档承诺但实现缺失的方法：`M5Msgbox`/`M5Win` 的 `get_text/set_text/set_long_mode/set_shadow/unset_shadow`、`M5Button.unset_shadow/set_pressed_effect` | 需决定“补实现”还是“删文档”，且涉及真机复验 |
| `#13` | `M5.Power` 返回值异常（`getType()` 返回 bool、`getExtCurrent==getExtVoltage`、`getPortVbus/getPortCurrent` 恒 `None`）且多方法缺文档 | 返回值语义属绑定缺陷，需改代码 |
| `#14` | `hardware.RTC` 完全无 API 文档，且 `init()` 与 `datetime()/local_datetime()` 参数布局不一致 | 需要撰写新文档页并覆盖 6 个入口，附件与示例需逐个确认 |
| `#15` | 板卡支持表/引脚表缺 StopWatch、音频示例引用的 `poweron_2_5s.wav` 在固件中不存在、StickS3 ADF 音频不可用 | 支持表按真机刷新与最小引脚表属新内容编写；音频示例需换资源或改机型说明 |

`#12` 中的 `M5Scale` `ROUND_INNER` 与 `#15` 中的 `#10` 引用属交叉引用，正文已说明关系。

## 5. MR 与交付状态

- 分支：`m5agent/uiflow2-fixes-20260922`
- 新增提交：`0391a91c`（本轮 8 处文档/示例修复 + 8 个生成 md）、`838c18a2`（同步移除 `m5ui/scale.py` docstring 里列出的 `ROUND_INNER`，保持文档一致）
- MR：`!563`（`Closes #6 #7 #8 #9 #10`）已追加评论说明本轮改动与新开 issue
- 未合并、issue 未关闭，最终由维护者评审

## 6. 未覆盖项与风险

- 本轮**未**跑真机：`#11`–`#15` 都是实机复测已经暴露的现象，但本次只做回顾、修复文档与立项，
  没有再次上电验证；
- 文档改动只到语法层验证，未做“重新构建固件 + 真机跑示例”的端到端复验；
- `unit/ncir2.rst` 的“缺括号”未定位到具体行，保留为待办；
- 支持表 / 引脚表 / LVGL 直连专章属新写内容，未在本轮产出；
- 台架专用改动（`MICROPY_HW_ENABLE_UART_REPL=1`）仍留在本地工作区，**未**进入 `0391a91c`。
