# 四款设备的惯导读数与 Cardputer-Adv 存储卡

## 坐标和单位

依次在 StickS3、Cardputer-Adv、CoreS3、StopWatch 上组合 UIFlow2 与同一测试逻辑。通过 QMP 给 BMI270 同步输入零向量及正负 X、Y、Z，幅度分别为 1 g 和 20 °/s。循环执行 M5.update、Imu.getAccel 及 Imu.getGyro。将六个值按顺序画成六块颜色，绝对值小于 0.1 显示白色，目标幅度误差超过 0.12 显示蓝色，正绿负红。该阈值只用于区分注入值及量纲。取帧前每组等待 1.4 秒。

[输入、固件和帧摘要](evidence/vectors.json)中 values 的前三位为加速度，后三位为角速度。StickS3 为 (+Y, −X, +Z)，其余三种为 (+X, +Y, +Z)，均相对于注入的芯片数据。对照 [M5Unified 实现](https://github.com/m5stack/M5Unified/blob/9aac9ffe76ad186583d9a155dc45bb98e551976c/src/utility/IMU_Class.inl#L121-L125) 和三张随文方向图。最初串口未取到应用输出，改读屏幕。StopWatch 首次采样点在圆形区域外，移动后亮度为一半，另一次误配基线被摘要检查拦下。使用匹配固件，把亮度设置为 255 后重新运行，保持颜色判据。

## 存储卡和页面

用 mformat 创建 64 MiB FAT32 虚拟卡并放入 PROBE.TXT。按 SDMMC slot 1、width 1、CLK 40、CMD 14、D0 39 初始化，挂载到 /sd。读文件、写回 REPLY.TXT、卸载、释放。宿主机 mtype 取回 SDMMC-1BIT-OK。另运行页面中的原样代码，加前后屏幕标记，结束帧全绿 32400 像素。见[存储测试](evidence/storage.json)。[页面检查](evidence/pages.json)用 Nuxt 打开中英日 12 个页面并由 Linux 虚拟机独立下载 Markdown 核对字节。

方向文字只描述已有示意图，StopWatch 本次只补程序读数。未测实物装配、静置重力、传感器误差、真实卡容量及兼容性。未更新在线服务。回退可单独撤回文档提交。
