# Unit Joystick2 的 U1 引脚与输入输出

## 复核

原图 eab10eb6fff047986983b4cb89cc73da1df5e1eb5a1df0bdced32c7deb2db26c 与[固件定义](https://github.com/m5stack/M5Unit-Joystick2-Internal-FW/blob/e850f0fe1420402380884ad02c5c3263a0445e32/code/app/joystick2/Core/Inc/main.h#L71-L78)及三语页面交叉核对。U1 的第 7 至 11 脚依次为 PA0 图中未接、PA1 按键、PA2 纵轴、PA3 横轴和 PA4 RGB。[逐针查询](evidence/pins.json)原先 0/5，修订后 5/5。第二次生成无变化，分支和十九项本地试合并各通过 22 项单测。保留原有待核项。

[应用回放](evidence/cases.json)在记录型总线上执行 Arduino 示例和原固件回调。X 轴原始量 130、33500、65440 分别映射到 -4095、0、4095。按键低有效，红灯及关闭的写入有单独记录。UIFlow2 的同组写入为 300000ff、30000000。未运行 UIFlow1 或测量实际电压、机械行程与颜色。
