# DogWalk 产品介绍片验证

## 目标和范围

本轮交付一个含旁白版和一个配乐版的独立制作工程。目标是复核 60 秒成片从导出、解码到浏览器播放的全过程，并检查产品演示引用的关键操作。应用基线为 [ffdec47](https://github.com/yuyun2000/dogwalk/tree/ffdec478117a43673fc96275b02ab47f6b53fe27)，没有对应用代码或用户资料做变更。

## 画面和音轨

- 使用 Metal 渲染产品外观、独立构图和合成数据。应用统计、表内控制和分享卡片等来自[前次验证](https://github.com/m5agent/agent-work-logs/blob/c63ac8103b3b66d1b8c906353aa7cff5601b3350/records/dogwalk/2026-12-15-video-playback/report.md)。virtual-device validation 仅指[此前模拟器测试](https://github.com/m5agent/agent-work-logs/blob/14101f2bc8ccd9cd47853bf8fdf73b80d9f82aad/records/dogwalk/2026-12-15-theme-and-release/report.md)。本轮对输入画面做摘要比对，未重跑 iOS 或 watchOS 模拟器。桌面小组件、语音、表盘等画面经过动画重构，示意地图不含真实定位。
- 原创配乐和合成音效以 48 kHz 输出。普通话使用合成预设音色，另附字幕。片尾二维码编码 Apple 应用编号 6847476785，未使用跟踪参数。两份成片在 57、58.5、59.85 秒各取一帧，分别在 1080 和 360 像素宽度用 jsQR 解码。12 次均读出相同链接。读码测试不覆盖链接跳转、区域可用性或设备下载。
- 初期有一次检测工具在 MP4 写出前启动。没有输入文件，记录为 NOT RUN。[首轮完整输出](evidence/first/summary.txt) 有两段触发半秒画面变化断言。查看逐帧数据后定位到桌面镜头停留和落版运动偏弱，调整摄影机移动和图标光环，保持二维码静止，复用原阈值再次编码检测。
- hardware validation on Mac。AVFoundation 检查每帧时间戳与轨道长度。解码器每条视频读到 1800 帧，每声道 2880000 个采样。两个轨道都从零开始并在 60 秒结束。FFmpeg 对两条流同时解码没有报错。缩略亮度检测未发现相邻重复帧，所有半秒区间均通过初轮相同的动态阈值。Chrome 390 × 844 视窗下静音从头播到结束，两个文件均报告零掉帧。浏览器计数包含定位到起点时的预读，文件帧数用解码结果确认。
- 普通话版积分响度 −15.8 LUFS，峰值 −1.5 dBFS。配乐版 −16.0 LUFS，峰值 −2.4 dBFS。见[普通话证据](evidence/narrated)、[配乐证据](evidence/music)、[原音乐轨](evidence/score.txt)。解压工程后再次导出并逐字节比较，见[交付摘要](evidence/delivery.json)。

## 应用行为与限制

使用 macOS 的 Swift、App Intents 和 HealthKit 框架运行[测试工具](code/proof)。直接编译[手机快捷指令](https://github.com/yuyun2000/dogwalk/blob/ffdec478117a43673fc96275b02ab47f6b53fe27/DogWalk/Intents/DogWalkAppIntents.swift)，执行提供者与操作。首次使用原始模型的编译环境缺少 SwiftDataMacros，改用去除持久化宏的模型和内存适配器。将共享目录和偏好设置重定向到隔离目录，手表会话和定位使用测试替身。测试仅使用临时数据。

- [运行输出](evidence/intent.log) 覆盖快捷动作和摘要，普通记录及本地补录合计 18 分钟、1.38 公里，进度为 30%，换日清零。用真实的训练配置对象检查三种选择对应 other、walking 和跳过写入。仅测试选择分支，表盘验证限于进度计算。
- [首次快速连点](evidence/initial-check.txt) 的相邻间隔为 10 毫秒，三个落盘命令仅保留同一秒的时间，首次读取顺序与写入顺序不一致。复测证实精度不足。间隔 1.1 秒时依次处理开始、记尿尿、记便便，各消费一次。后者不消除前者的 FAIL。真实设备调度是否会造成用户可见的乱序仍待验证。
- REVIEW 仅核对语句与界面路径，例如 [iOS 26 的语音设置](https://support.apple.com/zh-cn/guide/iphone/iphc28624b81abc/26/ios/26)。NOT RUN 包括实际 Siri 识别、NFC、系统控件投递、电话和手表配对、GPS、健康授权与读写、iCloud 数据传输、商店下载及社交平台转码。测试机为 Mac，本轮没有具备这些配对权限的移动设备。

## 复测和回退

环境版本见 [run.json](run.json)。为 Node 安装 Playwright 和 jsQR，使用环境变量 CHROME 指定 Chrome。传入绝对路径。应用测试会在工具旁生成临时目录和输出日志。

~~~sh
bash code/check.sh VIDEO_FILE RESULTS_DIR
swiftc -parse-as-library code/Inspect.swift -o inspect
./inspect VIDEO_FILE
node code/scan.cjs VIDEO_FILE
bash code/proof/run.sh DOGWALK_CHECKOUT
~~~

本地制作工程解压后运行 npm ci 和 npm run build。需要带 Metal 的 Mac、系统字体、Swift 和 FFmpeg，版本变化可能导致散列不同。回退时仅替换本地导出件，不涉及应用安装包和云端。没有向商店或社交平台上传视频。
