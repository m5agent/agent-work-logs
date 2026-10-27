# 线上问答复现摘要

采集时间：`2026-10-27`（Asia/Shanghai）

接口：公开 M5Stack chatbot 流式接口。以下内容为回答器输出摘要，不是未经处理的完整 SSE。

## 查询 1：明确询问型号

问题：

```text
M5Stack Basic 的传感器型号是什么？
```

检索前改写：

```text
M5Stack BASIC MPU6886 IMU 传感器 规格
M5Stack Core Basic 产品规格 六轴姿态传感器
Basic Core Basic SKU A010 SH200Q 六轴加速度传感器 按键
```

最终回答摘录：

```text
Basic 板上唯一的传感器是六轴 IMU；
Basic v1.0 = MPU9250
Basic v2.6 = MPU6886
Basic v2.7 = MPU6886 或 SH200Q
```

这与 `m5core_compare.json` 和 `controller_i2c.json` 中的 Basic SKU 数据冲突。第一轮改写已在用户没有提供芯片型号时注入 `MPU6886`。

## 查询 2：口语化询问

问题：

```text
basic的传感器
```

最终回答摘录：

```text
关于 M5Stack Basic 可以连接哪些传感器；
按 PORT.A / PORT.B / PORT.C 解释 I2C、GPIO/ADC/PWM、UART 传感器。
```

回答把“Basic 的传感器”解释为外接传感器能力，没有先说明 Basic 本身是否含板载传感器。

## 查询 3：询问有哪些传感器

问题：

```text
M5Stack Basic 的传感器有哪些？
```

最终回答摘录：

```text
结论：M5Stack Basic（SKU:K001）没有板载传感器芯片。
官方 Basic 产品页的规格表里没有 IMU，也没有麦克风。
```

同一主题下，三组查询得到三个不同口径。

## 索引侧观察

官方 MCP 在 Basic 相关查询中能返回：

- `Basic (SKU:K001)`
- `Basic v2.6 (SKU:K001-V26)`
- `Basic v2.7 (SKU:K001-V27)`
- `Gray (SKU:K002)`，其描述明确把 Gray 定义为 Basic 的升级版并列出 IMU；
- GitHub DeepWiki 的 `M5Unified`/`M5Stack` 摘要，其中按 board family 列有 `MPU6886/SH200Q`。

因此资料并非完全没有入库；主要问题是多来源口径冲突和回答器跨型号推断。
