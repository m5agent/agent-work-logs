# UIFlow2 剩余 issue 复核与文档修复报告

## 一、评估口径

约束：**只修 bug**——不改接口、不新增功能、不做大改动。

因此判据是：**文档与实现不一致**属可修（改文档即可）；**实现行为本身有误或缺失**属不可修
（需要改绑定、重编固件、真机复验）。

## 二、逐条结论

| Issue | 结论 | 原因 |
| --- | --- | --- |
| #11 未初始化即用 `lv.*` 静默挂死 | **文档侧已修**，运行侧不可修 | 补前置条件属文档缺口；把静默挂死改成报错属运行时行为变更 |
| #12 文档承诺的方法不存在 | **已修**（文档） | 5 条错位条目删除，1 条真实缺口标注 |
| #13 `M5.Power` 返回值异常 | 不可修 | 修正返回值语义属接口行为变更，需改绑定 + 真机复验 |
| #14 `hardware.RTC` 无 API 文档 | 不可修 | 属**新写内容**（且需从源码推导 API，有写错风险） |
| #15 支持表缺板卡、音频资源不存在 | 不可修 | 需逐能力真机证据 + 新写引脚说明，超出「修 bug」范围 |

## 三、方法可用性的核对方法

不看文档表面，而是解析绑定的 method 表与 Python 实现：

1. 从 `lv_binding_micropython/gen/lv_mpy_example.c` 提取 `msgbox_locals_dict_table`、
   `win_locals_dict_table`、`obj_locals_dict_table` 的方法名；
2. 与 `m5stack/libs/m5ui/*.py` 里 `def` 的方法名取并集；
3. 该并集即「类上实际可调用」的方法集合；
4. 与文档 `py:method::` 列表逐条比对。

结果：`M5Msgbox` 文档 21 条中只有 3 条不存在（`add_close_button` / `set_text` / `set_long_mode`）；
`M5Win` 文档 20 条中有 3 条不存在（`set_text` / `set_long_mode` / `get_text`）。

## 四、更正此前误判

原 #12 报告称 `M5Msgbox` 的 `get_text` / `set_shadow` / `unset_shadow` 在真机报 `AttributeError`。
按当前分支源码核对：

- `get_text` 来自 `lv.msgbox` 绑定（`mp_lv_msgbox_get_text_mpobj`），**存在**；
- `set_shadow` / `unset_shadow` 在 `m5ui` 方法集合中，`M5Base.__getattr__` 会代理，**存在**。

因此原判定不成立。推测原因是拿**当前分支的文档**对比了**设备上的旧版固件**——属版本差异，
不是文档写错。已在 issue 中更正。

另：`m5ui/scale.rst` 的 `ROUND_INNER` 说明此前已随提交处理，无需再改。

## 五、实际改动

| 文件 | 改动 |
| --- | --- |
| `m5ui/msgbox.rst` | 删除 `set_text`、`set_long_mode`；`add_close_button` 标注为未实现 |
| `m5ui/win.rst` | 删除 `set_text`、`set_long_mode`、`get_text` |
| `m5ui/index.rst` | `m5ui.init()` 补充直连 LVGL 的前置条件与失败表现 |

判断依据：被删条目的正文与示例操作的是 `label_0` / `button_0`，属从其他页面错位复制；
而 `add_close_button` 的示例是 `msgbox_0.add_close_button()`，属真实缺口，故标注而非删除。

## 六、验证

- 改动前后用 docutils 解析同一组文件，**错误类别数一致**（均为 Sphinx 专有指令的既有报错），未引入新的解析问题；
- `git diff --check` 通过；
- 提交只含上述 3 个文件，仓库里既有的子模块与板级改动**未**被带入；
- 已推送至 MR 分支，MR 未合并、issue 未关闭，等维护者评审。

## 七、未覆盖

- 未做 Sphinx 完整构建（环境未装，且与本次改动无关）；
- 未上机复验（改动为纯文档）；
- #13/#14/#15 未处理，原因见上表。
