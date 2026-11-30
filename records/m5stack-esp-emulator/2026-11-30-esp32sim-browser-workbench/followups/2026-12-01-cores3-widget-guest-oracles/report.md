# CoreS3 控件例程交互判据

浏览器 WASM 虚拟设备验证。工作台 `e21cfc3b8276bbda0206d1aabac79053cc5eafa9`，esp32sim fork `ffa8e7615228a5c4d41ed4a8b7f1f06df27f8e4b`，WASM `e8f960f53d3285eb07ae9359a1dfe5ad37e6f65b0f386ee39657e2561ce870f7`，CoreS3 UIFlow2 v2.5.3 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。每一份固定原源码都通过编辑器 Run 送入独立来宾，读取真实 LCD 缓冲和串口。触摸通过工作台平面触屏送入，原竖屏示例按物理画面坐标操作。七个 Worker 全部回收。

| 原例程 | 原程序运行结果 |
| --- | --- |
| Button | 实际按住与松开，LCD 标签显示 pressed、released |
| Checkbox | 点击禁用项没有改变屏幕，再点击活动项时显示 checked、unchecked |
| Slider | 点击两个位置使 LCD 标签由 25 改为 15、85 |
| Switch | 点背景无变化，两次切换产生 checked、unchecked 串口输出。开关区域绿色像素 0→1176→0 |
| Line | 实际触摸拖动后，原折线范围之外出现 670 个新的蓝色像素 |
| Canvas | 固定采样核对画布背景和不透明度层，100%、50%、20%、0% 对应四种 RGB565 合成色 |
| Arc | DOCS-DEFECT。官方 Arc 源文件第 47 行创建 M5Switch，和 Switch 源文件逐字节相同。实跑产生相同开关事件 |

这些源摘要和互动证据来自本地静态导出。正式站复验另记。 [逐条证据](evidence.summary.json) · [Arc 原文件第 47 行](https://github.com/m5stack/uiflow-micropython/blob/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/m5ui/arc/cores3_arc_event_example.py#L47)
