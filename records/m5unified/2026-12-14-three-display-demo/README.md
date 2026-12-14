# M5Unified 三种屏幕的离线动画

| 项目 | 记录 |
| --- | --- |
| 日期 | 2026-12-14 |
| 结果 | PASS（限定三款设备的启动、进度和画面） |
| 工作类型 | hardware_test |
| 问题来源 | 自制演示程序，无外部工单 |
| 源码版本 | [OpenDay.ino](code/OpenDay/OpenDay.ino) 的 SHA256 为 `ed0614e53e232981f318c116f3d920161d6cccc5250bbca3ff0935262c491b97`，两款非点阵板的构建差异见报告 |
| 环境 | Arduino CLI 1.6.0、m5stack:esp32 3.3.10-a、M5Unified 0.2.22、M5GFX 0.2.30，原生 esp32sim |

## 结论

CoreMatrix 用 16×16 点阵滚动显示字符，StickS3 显示像素机器人，StopWatch 在表盘上画三条运动轨迹。三款设备均能离线循环播放，可根据串口帧号检查是否继续运行。

## 关键证据

- **hardware validation** 三份合并镜像分别写入对应设备，读到递增的 `OPEN_DAY_READY` 帧号。每台保留两次相机采集的摘要。
- **virtual-device validation** 三次原生模拟分别使用同一机型的实机输入文件。每次都收到启动标记，两次取帧的哈希不同，停止后释放可写 Flash。

## 文件

[复现步骤、首轮发现与限制](report.md) · [运行参数](run.json) · [脱敏证据](evidence/summary.json) · [可重建工程](code/OpenDay/OpenDay.ino)。没有需要应用到上游库的补丁。

## 未覆盖项

未测试功耗、触摸、射频或长期耐久性。StopWatch 的虚拟输出边长与应用画布相差两个像素，不据此判断边缘像素一致性。
