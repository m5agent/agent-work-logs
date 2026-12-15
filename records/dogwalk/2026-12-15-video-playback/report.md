# DogWalk 竖屏视频验证报告

## 目标

交付一支中文竖屏短片，并确认手机比例下可读，视频、音轨和封面可正常使用。指定的应用基线为 [ffdec47](https://github.com/yuyun2000/dogwalk/tree/ffdec478117a43673fc96275b02ab47f6b53fe27)。应用仓库保持原状。独立工程包含动画源码、分轨、测试工具与导出脚本。此记录只发布测试方法、运行证据和文件散列。

## 执行路径

- hardware validation on Mac。使用 macOS 26.5.1、Swift 6.3.3、Node.js 26.14.0、FFmpeg 9.0.2、Playwright 1.62.1 和 Chrome 159.0.8154.59。生成 1080 × 1920 的 30 fps 画面，H.264 4:2:0，BT.709，AAC 双声道。
- hardware validation on Mac。用 [产品分享视图](https://github.com/yuyun2000/dogwalk/blob/ffdec478117a43673fc96275b02ab47f6b53fe27/DogWalk/Views/Walks/WalkShareCardSheet.swift) 生成隐私日记，AppKit 承载 SwiftUI，测试内存模型替代持久化环境。两张图均为 1080 × 1440，合成轨迹从 201 点裁成 139 点，内容选项变化可在 [日志](evidence/share.log) 核对。地图为原创示意插画，未使用真实定位。首页的两个状态来自 [已有 SwiftUI 测试](https://github.com/m5agent/agent-work-logs/blob/85ca03ee7344fc63dc0311d21bf1e95bf3623a86/records/dogwalk/2026-12-15-layout-and-map/report.md)，中间过渡为广告动画。
- virtual-device validation。统计页和手表实况使用 [iOS 与 watchOS 模拟器既有合成数据](https://github.com/m5agent/agent-work-logs/blob/14101f2bc8ccd9cd47853bf8fdf73b80d9f82aad/records/dogwalk/2026-12-15-theme-and-release/report.md)。核对原图散列，并对比对应页面源文件。此轮没有重新启动模拟器。开遛图与应用图标取自应用仓库，设备外框由程序绘制。

## 复测方法

将本地交付文件传入下列命令。浏览器验证要求 Node 可解析 Playwright，环境变量 CHROME 可指定已安装的 Chrome。Swift 检查使用 Apple 平台的 AVFoundation。

~~~sh
bash code/check.sh VIDEO_FILE RESULTS_DIR
swiftc -parse-as-library code/Inspect.swift -o inspect
./inspect VIDEO_FILE
~~~

在交付的独立工程中运行 npm ci 和 npm run build 可再次导出素材。中文和拉丁字形依赖系统字体。音频使用固定种子合成，原始输出见 [音轨记录](evidence/audio-source.txt)。在其他字体或编码器版本下散列可能变化，须重新检查布局和响度。

## 迭代和结果

- 初版抽帧发现手表时间裁切、标题与推近的统计页重叠、日记卡过渡时有轨迹残留。调整取景范围、文字退出时点与图层遮盖区域。按半秒抽看整条成片，另核对每段转场，保留原始分辨率。重编码采用较轻的纸张纹理和明确的色彩标记。
- [格式探测](evidence/probe.json) 和 [亮度检查](evidence/frames.json) 覆盖全部 960 帧。FFmpeg 同时解码两条轨道无报错。音频综合响度 −15.6 LUFS，峰值 −1.6 dBFS。[音频测量](evidence/loudness.txt)
- Chrome 在 390 × 844 窗口静音播放。[首次](evidence/playback-initial.json) 播放质量接口计 960 帧，有 1 帧未呈现。[复播](evidence/playback-repeat.json) 等待可播放后从头开始，接口计 964 帧，未报告掉帧。浏览器接口包含重新定位时的解码行为，文件帧数按逐帧解码结果判定。
- 首次原生检测依赖每个已解码图像的 duration，得到无效数值，检查中断。保留 [初测摘要](evidence/initial-summary.txt)。更正检测工具，遇到无效时长时使用实际轨道的最小帧时长，并逐帧核对呈现时间戳与序号。比对两个轨道起点和总时长，[复测通过](evidence/native.log)。

## 限制和回退

未执行实体 iPhone、第三方应用接收、外部渠道上传或商店审核。若需回退展示素材，移除交付目录的导出件即可，不涉及安装包、用户数据或云端变更。
