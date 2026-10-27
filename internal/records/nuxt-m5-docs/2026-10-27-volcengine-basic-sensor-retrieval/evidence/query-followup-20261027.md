# 同题 follow-up：回答恢复正确

采集时间：`2026-10-27T15:10:13+08:00`（Asia/Shanghai）

命令：

```bash
node code/reproduce-basic-sensor.mjs "M5Stack Basic 的传感器型号是什么？"
```

检索改写：

```text
M5Stack Basic 传感器 IMU
Basic K001 主板 规格 MPU9250 IP5306
Basic 与 Gray 区别 MPU9250 九轴 不带 IMU
```

最终回答摘录：

```text
结论：M5Stack Basic（SKU:K001）板载没有 IMU／传感器
如果要 IMU，需要选择 Gray 或外加 Unit
Gray（K002）是 Basic 的升级版，集成 IMU MPU6886 + BMM150
```

该结果与 SKU 级选型数据一致，但与先前同问题的错误 IMU 型号回答不同。因此，线上问题表现为回答链路非确定性漂移，而不是 Basic 文档完全未入库。
