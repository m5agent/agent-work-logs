# 审查服务 AI 审查与内容字段改造报告

## 1. 背景

用户指出网页点击审查时：

- Codex 按钮是灰色；
- 结果没有发回 Burner；
- conclusion 里有整段串口输出；
- 没看到标题、描述等内容字段审查。

这些判断都是正确的。原 MVP 的行为是确定性规则审查，`submit_enabled=false`，且详情页只展示事件和证据文件。

## 2. 修改

### AI 审查

- 网页 `AI 内容审查（Codex）` 开关已启用，默认勾选；
- 每个 job 持久化 `use_codex`；
- worker 为勾选任务创建独立 Codex session；
- 保存 `thread_id`、input/output tokens 和 AI 中文 reason。

### 内容字段

进入 AI 和规则审查的字段包括：

- 标题 `firmwareName`
- 版本名 `versionName`
- 固件描述
- 版本描述
- 分类
- 设备名 / 设备编码
- 源码地址
- 封面地址

详情页会逐项展示，AI 结论为中文。

### 中文结论

最终 conclusion 改为简洁中文，例如：

```text
[SIM_VERIFIED-启动/UI] 源BIN SHA256/大小匹配；stopwatch仿真烧录、启动和首帧通过；标题、版本、描述和设备字段已检查；未提交审批。
```

串口原始内容保留在 evidence，不再拼进 conclusion。

### Burner 提交

新增 `POST /api/reviews/{id}/submit`：

- 必须显式 `confirm=true`；
- 受 `submit_enabled` 开关保护；
- 会先 claim 获取 lease token，再提交中文 conclusion；
- `passed=true` 可能直接发布固件，所以当前默认关闭。

## 3. 实测

MotoNav v7.12.3：

- Codex thread：已创建；
- input tokens：`28795`；
- output tokens：`76`；
- AI 结论：`导航固件与设备描述一致，内容合规。`
- effective static：`app0` 有效，`app1` 为空 OTA 槽；
- 虚拟设备修复后：`SIM_VERIFIED`；
- Burner 提交：**NOT SENT**。

## 4. 当前状态

- AI 审查：已接通；
- 内容字段：已审查并展示；
- 中文结论：已生成；
- Burner 提交：有接口，但默认未启用；
- 若要自动/点击提交，需要将运行时 `submit_enabled` 改为 true，并接受 `passed=true` 可能发布的风险。

## 5. 交互与状态差异补充

服务现在每个模拟器任务自动执行：

- 触摸屏幕中心；
- 按键 `a`；
- 左滑；
- 按键 `b`；
- 每次输入后抓 framebuffer 并比较 SHA-256；
- QOM 前后 snapshot + diff；
- Flash 前后 snapshot + diff；
- 静态字符串扫描（仅线索，不是病毒检测）。

MotoNav 结果：

- 4 项输入全部被接受；
- 3 项产生画面变化；
- `a` 键从 MotoNav 首页切换到 MUSIC；
- `b` 键返回首页；
- QOM diff 只有 RTC 时间变化；
- Flash diff `changed_bytes=0`；
- 静态字符串 12,798 行，未发现 URL/IP/常见恶意关键词；
- 没有 AV/YARA/网络行为沙箱，不能声称无毒。

证据：

- `evidence/interactions.json`
- `evidence/qom-diff.json`
- `evidence/flash-diff.json`
- `evidence/security-static.json`
