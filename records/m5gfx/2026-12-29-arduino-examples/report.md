# StopWatch 和 StickS3 的 Arduino 示例

## 运行方式

在板包中选 m5stack:esp32:m5stack_stopwatch，打开 [BarGraph](https://github.com/m5stack/M5GFX/blob/7b6f7d104c910a924e679af249334c17f8d132c3/examples/Basic/BarGraph/BarGraph.ino)。编译合成 16 MiB 镜像，在 m5stopwatch 虚拟板读取三帧 466 × 466 图像。[三语页面与运行记录](evidence/watch.json)含例程路径和三帧摘要。将原先带问号的名称换成菜单路径和固定版本链接。

用 m5stack:esp32:m5stack_sticks3:CDCOnBoot=cdc 编译 ScrollGraph，生成合并镜像并使用 m5sticks3 虚拟板运行。四帧 135 × 240，相邻帧有 748、1167 和 1503 个像素变化。对照 Arduino CLI 命令帮助，执行板型列举与编译。上传与串口监视只核了参数。

## 交叉核对

用 [M5Unified 固定版本](https://github.com/m5stack/M5Unified/tree/9aac9ffe76ad186583d9a155dc45bb98e551976c) 构建在 StickS3 上打印枚举值的程序。串口出现 ENUM board 26 / imu 6 / bmi270 6 和 END_ENUM。对照三语列表共 264 项，另每种语言 8 个别名与头文件相符。未逐台测试其他机型识别。

同一板型执行文档示例，内部总线地址 0x68、寄存器 0x00，串口为 scan=1 read=1 id=0x24。扩展示例 direct=0x24 seq=1 stop=1 via=0x24 found=1 edge=1/1，停用后 disabled=0 read=0 value=0。第一次因缺少启动文件的对照副本未运行，补齐同版板包文件并复核镜像后通过。三语各 12 个方法声明和代码与验证版本一致。

[各程序摘要](evidence/fixtures.json)列出模型、镜像和画面摘要。未在实物烧录、测电平或评价显示性能。文档可以分项撤回。
