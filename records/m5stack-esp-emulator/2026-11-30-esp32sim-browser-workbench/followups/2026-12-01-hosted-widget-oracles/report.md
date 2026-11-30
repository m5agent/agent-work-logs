# CoreS3 控件例程正式 Pages 复跑

虚拟设备验证。[部署 46476741325](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46476741325) 的线上清单 SHA-256 `e42b4f52cb348ee3f9fb4691020ee3f497b817c9347e39bd76c121cbabcdf89b` 前后一致。工作台 `9d90b90e3cdc3ba00b9e020e5607a2dd4c7a89c3`，esp32sim `b4f231005cf48d8d3d539929f711ff04c3bb4c8b`，WASM `300bff3079358e01015cbec5233c710b178eeb9c4367b0843bc25ffd689d9227`，CoreS3 UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。七份固定原码从编辑器 Run 在独立来宾运行，输入通过工作台平面虚拟屏。

| 原例程 | 实际证据 |
| --- | --- |
| Button | 按住和松开分别显示 pressed、released |
| Checkbox | 禁用项保持原画面，活动项切换 checked、unchecked |
| Slider | 实际点击使原标签从 25 转为 15 和 85 |
| Switch | 背景触摸没有切换；checked、unchecked 串口与 0→1176→0 绿色像素对应 |
| Line | 原画面之外经触摸拖动新增 670 个蓝色像素 |
| Canvas | 五个画面坐标复核了各透明度色层的 RGB565 合成结果 |
| Arc | 官网原文件与 Switch 原文件字节一致，来宾产生实际开关事件。 [Arc 源文件](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/m5ui/arc/cores3_arc_event_example.py#L53) |

首轮 Switch 已切到 checked，第二次动作未触发 unchecked。独立复跑调整触摸停留，验证完整切换并回收 Worker。保留了首轮记录。最终 6 条提升为语义验证，Arc 转为文档缺陷。

[逐条证据](evidence.summary.json)
