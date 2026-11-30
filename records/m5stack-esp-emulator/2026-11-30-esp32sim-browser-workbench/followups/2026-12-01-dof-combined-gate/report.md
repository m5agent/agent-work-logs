# CoreS3 DoF 与 BMM350 工作台复验

虚拟设备验证。工作台 `d66b09cafc66f54d2bf3a24c7c7d1b469aa91e8e` 使用 esp32sim `ffa8e7615228a5c4d41ed4a8b7f1f06df27f8e4b`、WASM `e8f960f53d3285eb07ae9359a1dfe5ad37e6f65b0f386ee39657e2561ce870f7` 和 CoreS3 UIFlow2 v2.5.3 固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。工作台从固定公开版本读取 5 份原例程，核对各自 SHA-256 后通过实际编辑器运行。各例程独立启动，挂接 Port A GPIO2/GPIO1 上对应的 BMI270、BMM350 和 SPL06-001。所有 Worker 均回收。

| 原例程 | 实际控制器和屏幕 |
| --- | --- |
| DoF6 | BMI270 读取增长，A 和 B 切换使来宾俯仰显示约 26° 和 0° |
| DoF9 | BMI270 与 BMM350 读取增长，磁航向显示约 110° 和 162° |
| DoF10 加速度 | BMI270 读取增长，原屏幕条形图红色像素 1200→910→1200，绿色 904→614→904，蓝色 1307 保持 |
| DoF10 气压 | SPL06-001 读数增长，来宾显示 1013.25→890.0→1013.25 hPa，高度到 1080.7 m，温度 25 °C |
| BMM350 | BMM350 读取增长，原屏幕 X 轴约 −7.07→−42.42→−7.07 µT，温度 25 °C |

五个未挂接对照使用相同原码，来宾报告 BMI270 缺失或 `OSError: 261`，输入控制被拒绝。加速度和 BMM350 原竖屏布局裁掉了部分标签，验收使用原程序可见的图形和数值。校准、噪声、温漂与实际物理测量未执行。

## 回归

- Fork release workspace 2072 通过、native 与 WASM Clippy 通过、四组 sentinel 每组 3 次通过。CoreS3 15/15，ADV 11/11。Tab5 为 25 PASS、1 条既有 DOCS-DEFECT 和 2 条缺少独立例程的 NOT RUN。
- Host Python 2605 条，11 跳过。Node 浏览器契约、四个生成配置检查、diff 和 PR 范围检查通过。
- ADV 三组原 CAP 配对独立运行，关闭后剩余 0 Worker。Audio Module 三份原例程与未挂接对照通过，WAV 相关系数 0.98815，来宾 PCM 和 WebAudio 一致，暂停恢复保持原信号，录音为 733.4 Hz，未挂接无非零数据。
- 同一 Cargo 目标目录切换 fork 时曾复用旧的依赖产物。源档案现在用新修改时间解包，Cargo 能重新检查源码。DoF 从该构建路径再次构建，与原复验 WASM 的 SHA-256 一致。

正式 Pages 复验另记。 [原码摘要、控制器计数和来宾帧](evidence.summary.json)
