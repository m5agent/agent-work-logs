# 方法可用性核对

## 方法

从绑定的 method 表与 `m5ui` 的 Python 定义取并集，得到类上实际可调用的方法集合，再与文档比对。

## M5Msgbox（文档 21 条）

不存在的 3 条：

| 条目 | 证据 |
| --- | --- |
| `add_close_button` | 绑定仅暴露 `close` / `close_async` / `get_active_btn` / `get_active_btn_text` / `get_btns` / `get_close_btn` / `get_content` / `get_text` / `get_title`；Python 侧与 `obj` 通用集中均无 |
| `set_text` | 绑定中无 `msgbox_set_text`；`M5Base` 与 `obj` 通用集均无 |
| `set_long_mode` | 同理 |

存在的（此前被误判为不存在）：`get_text`（`lv.msgbox`）、`set_shadow` / `unset_shadow`（`m5ui` 方法集）。

## M5Win（文档 20 条）

不存在的 3 条：`set_text`、`set_long_mode`、`get_text`。

`M5Win(lv.win)` 的专有方法为 `add_btn` / `add_title` / `get_content` / `get_header`。

## M5Button

`unset_shadow()` 源码中即为 `raise NotImplementedError`，但 `m5ui/button.rst` **并未文档化**该方法，
因此属**实现缺口**而非文档错误；补齐它需要实现功能，超出本轮约束。

## 文档条目性质区分

| 类型 | 判据 | 处理 |
| --- | --- | --- |
| 错位复制 | 正文/示例操作的是别的对象（如 `label_0`） | 删除 |
| 真实缺口 | 示例操作的就是本对象（如 `msgbox_0`），但绑定未暴露 | 标注为未实现，不删 |
