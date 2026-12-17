# DogWalk 上架介绍片播放与操作路径验证

- 日期 2026-12-17
- 工作类型 code_change，独立视频制作工程和复测工具。未改动应用。
- 来源 [DogWalk](https://github.com/yuyun2000/dogwalk/tree/ffdec478117a43673fc96275b02ab47f6b53fe27) 的产品演示
- 环境 Apple Silicon Mac、macOS 26.5.1、Swift 6.3.3、FFmpeg 9.0.2、Chrome 159
- 结果 视频交付 PASS，应用路径抽测 PARTIAL，同一秒内连续指令的时间精度 FAIL

## 结论

两份 60 秒竖屏视频的声音和图像都完整解码，浏览器从头播至结束。解压制作工程并重新导出后，旁白版、配乐版、封面和字幕的文件摘要均与交付件一致。应用模块使用本机合成数据运行，系统集成未在手机或手表上复测。

## 关键证据

- [初轮观察与复测原因](evidence/first/summary.txt) 和 [交付摘要](evidence/delivery.json)
- [普通话旁白版](evidence/narrated) 与 [配乐版](evidence/music) 的 AVFoundation、Chrome、音量、帧变化和读码记录
- [首轮指令测试](evidence/initial-check.txt) 和 [分层复测](evidence/intent.log)

## 文件与未覆盖项

[详细报告](report.md) · [运行清单](run.json) · [复测工具](code) · [证据](evidence)。未修改应用，无应用补丁。未在实体手机上下载、授权健康访问、激活 Siri 或配对手表。成片和制作工程仅本地交付。
