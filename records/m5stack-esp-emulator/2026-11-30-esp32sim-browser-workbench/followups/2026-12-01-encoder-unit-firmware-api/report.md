# CoreS3 两个编码器电机 Unit 原例程的固件 API 不匹配

虚拟设备验证。[正式 Pages 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325) 工作台 `9d90b90e3cdc3ba00b9e020e5607a2dd4c7a89c3`，esp32sim `b4f231005cf48d8d3d539929f711ff04c3bb4c8b`，WASM `300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`。线上清单前后均为 `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b`。CoreS3 UIFlow2 v2.5.3 固件 SHA-256 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。

| 原例程 | 原来宾错误 |
| --- | --- |
| Encoder4MotorDriverUnit | 原第 10 行导入类时，来宾 `unit/__init__.py:159` 抛出 `AttributeError: Encoder4MotorDriverUnit`。 [源码](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/encoder4_motor_driver/m5cores3_unit_4encoder_motor_driver_basic_example.py#L10) |
| EncoderMotorDriverUnit | 原第 10 行导入类时，同一来宾入口抛出 `AttributeError: EncoderMotorDriverUnit`。 [源码](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/unit/encoder_motor_driver/m5cores3_unit_encoder_motor_driver_basic_example.py#L10) |

核对两份原文件摘要后通过工作台 Run 执行。在各自同一固件会话中单独查询类是否导出，两个类均不存在，`machine.Pin` 正常导出。两次 Worker 正常停止。首轮把错误类型预期为 ImportError，实际为 AttributeError，复跑保留来宾实际错误并执行了独立对照。两条按该固件版本的 API 不匹配记录。

[源码和控制输出摘要](evidence.summary.json)
