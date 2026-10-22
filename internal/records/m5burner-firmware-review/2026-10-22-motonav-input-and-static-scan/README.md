# MotoNav 交互测试与安全扫描边界

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`hardware_test`（模拟器交互 + 静态字符串检查）
- 对象：MotoNav v7.12.3，StopWatch

## 结论

已补做模拟器交互：

- 模拟触摸 `233,233` 被接受，framebuffer 发生变化；
- 模拟按键 `a` 被接受，界面从 MotoNav 首页切换到 `MUSIC` 页面；
- 说明模拟器输入链路和固件对按键事件的响应可用。

未做：

- 真机点击/触摸：测试中心当前没有触摸/点击注入 API，`NOT RUN`；
- 病毒/木马检测：没有 ClamAV/YARA/Binwalk 或动态网络沙箱证据，`NOT RUN`；
- 不能把静态字符串检查或 UI 交互当成“无毒”结论。

## 证据

- `evidence/summary.json`
- `evidence/before.png`
- `evidence/after-touch.png`
- `evidence/after-key.png`
- `evidence/static-strings-summary.txt`
