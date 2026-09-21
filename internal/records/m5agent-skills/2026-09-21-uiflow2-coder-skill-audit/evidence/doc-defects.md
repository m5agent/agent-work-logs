# 文档代码块编译审计（summary）

- 采集时间：2026-09-21（Asia/Shanghai）
- 范围：skill 内置 docs/**/*.md 全部 python 代码块
- 方法：正则提取 ```python 代码块后逐个 compile()；不含运行时验证
- 脱敏：无（仅公开文档路径与错误信息）

```text
docs whose stem does not appear in file_tree.txt: 0 []
python code blocks: 2303
full-program blocks: 451
syntax errors: 9
 - base/dtu_lorawan_rui3.md # 6 line 3: invalid syntax. Perhaps you forgot a comma? |     app_key="<example-app-key-已隐去>"
 - chain/chainbus.md # 1 line 1: bytes can only contain ASCII literal characters | chainbus_0.send(1, 0x20, b"ÿ", 3000)
 - hat/servo8.md # 0 line 10: expected an indented block after 'for' statement on line 9 | servo.write_servo_angle(i, 90)
 - m5ui/chart.md # 8 line 3: unterminated string literal (detected at line 3) |     print("value changed)
 - m5ui/spinbox.md # 6 line 6: expected an indented block after function definition on line 5 | global page0, spinbox0
 - module/lorawan_rui3.md # 5 line 3: invalid syntax. Perhaps you forgot a comma? |     app_key="<example-app-key-已隐去>"
 - module/lte.md # 3 line 1: invalid syntax. Perhaps you forgot a comma? | comlte_0.chat((("OK", "AT"), ("OK", "AT+CGDCONT=1,"IP","CMNET""), ("OK", "ATD*99#")))
 - unit/op180.md # 0 line 10: expected an indented block after function definition on line 9 | global op180_0
 - unit/op90.md # 0 line 12: expected an indented block after function definition on line 11 | global i2c0, op90_0
```
