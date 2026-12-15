# DogWalk 竖屏视频播放与分享卡片验证

- 日期 2026-12-15
- 类型 code_change，独立动画与播放验证工具，未改动应用代码
- 来源 [DogWalk 源码](https://github.com/yuyun2000/dogwalk/tree/ffdec478117a43673fc96275b02ab47f6b53fe27)
- 环境 Apple Silicon Mac，macOS 26.5.1，Swift 6.3.3，FFmpeg 9.0.2，Chrome 159
- 结果 PASS，本机交付文件的解码、时间线和播放验证完成

## 结论

竖屏视频时长 32 秒。Apple AVFoundation 解码 960 帧，左右声道各 1,536,000 个采样点。两个轨道从零开始，在第 32 秒结束。浏览器两次播放都到达结束事件。

## 关键证据

- [文件及源码包摘要](evidence/delivery.json)、[格式](evidence/probe.json) 与 [时间线](evidence/native.log)
- [视频分帧检查](evidence/frames.json)、[音轨测量](evidence/loudness.txt) 和 [界面输出](evidence/share.log)
- [首次播放](evidence/playback-initial.json) 和 [复播](evidence/playback-repeat.json)

## 文件与边界

[详细报告](report.md) · [运行清单](run.json) · [复测工具](code) · [证据目录](evidence)。未修改应用，不涉及应用补丁。成片及制作工程仅本地交付。没有执行实体手机播放、平台上传或平台转码检查。
