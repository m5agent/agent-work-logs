# 从一段描述到可用的遛狗首页

## 目标和原因

基线 [6670ce6](https://github.com/yuyun2000/dogwalk/tree/6670ce6985be952c5819ad00a63a46949f3a2af2) 已有可配置模块。默认引导偏向配色，常用的简短输入无法完整指定模块取舍、半宽配对和按钮外形。主题入口重复，隐藏底栏标签后，原本只切换标签的操作没有独立页面可打开。分享图只绘制轨迹轮廓，取消隐藏地点也没有请求地图底图。现场 AI 回复未留存，无法判定当时出错的确切原因。

## 改动和兼容性

- [导入器](https://github.com/yuyun2000/dogwalk/blob/ffdec478117a43673fc96275b02ab47f6b53fe27/Packages/DogWalkCore/Sources/DogWalkCore/Codec/PastedLayoutPatch.swift) 支持简写与原完整字段。简写 modules 只列可见模块，省略整个字段则保留旧值。只换色保留简洁首页。必需的快捷操作、开始遛狗、遛狗页和设置页会保留。自定义卡片限现成模板和应用内动作，无任意代码执行入口。
- [首页](https://github.com/yuyun2000/dogwalk/blob/ffdec478117a43673fc96275b02ab47f6b53fe27/DogWalk/Views/Walks/WalksHomeView.swift) 与导入预览共用排版逻辑，连续半宽项配对，落单时占满一行。宽度不足 350 点或字号达到 xxLarge 时首页使用单列。天气等模块受实际数据限制。直角、切角、圆角和胶囊可按卡片与按钮指定。默认仅设置保留主题入口，旧方案显式指定的捷径继续有效。
- [导航](https://github.com/yuyun2000/dogwalk/blob/ffdec478117a43673fc96275b02ab47f6b53fe27/DogWalk/Views/Walks/HomeNavigation.swift) 给隐藏页补上菜单入口，并在当前导航栈打开原有档案和足迹页。已显示的页面继续切换标签。
- [分享卡](https://github.com/yuyun2000/dogwalk/blob/ffdec478117a43673fc96275b02ab47f6b53fe27/DogWalk/Views/Walks/WalkShareCardSheet.swift) 按记录提供日期、名字、路线、距离、时长、配速、四类打点与备注。仅用户选择路线、允许具体地点且轨迹有效时发起地图快照。用户恢复隐藏后清除旧图，默认裁去起终点，路线太短则省略。没有轨迹时可选择其余内容。照片和自由文字仍需分享者检查。GPX 导出未改动。

## 复测

从 [交付版本](https://github.com/yuyun2000/dogwalk/tree/ffdec478117a43673fc96275b02ab47f6b53fe27) 检出源码，再于本记录目录使用独立输出目录。Mac 运行命令需要图形会话，测试操作会使用测试窗口与剪贴板。Swift 测试脚本使用 Apple Silicon 和 Command Line Tools 的框架路径。浏览器脚本需 Node 26.14.0 能解析 Playwright 1.62.1，Chrome 159.0.8154.59，Python 3.13.15。地图与已上线指南需网络。

~~~sh
bash code/run.sh PATH_TO_DOGWALK OUTPUT_DIRECTORY
python3 code/verify-pages.py PATH_TO_DOGWALK
bash code/guide/guide.sh PATH_TO_DOGWALK LIVE_OUTPUT https://yuyun2000.github.io/dogwalk/
~~~

### hardware validation · Apple Silicon Mac

- [53 项 Swift 测试](evidence/swift.log) 与 [8 项 Python 测试](evidence/python.log) 通过。另用 [MCP 请求](code/mcp.py) 生成待确认的布局文件并由 Swift 解码。[日志](evidence/mcp.log) 覆盖双列、形状和导航。
- [首页测试](code/Dashboard.swift) 点击五种操作，检查两页各自显示或隐藏、默认和自定义菜单共八组组合，复核撤销与窄屏。[按钮](evidence/actions.png) · [双列预览](evidence/mac/02-layout.png) · [窄屏](evidence/mac/22-single-column.png)。
- [导入操作](evidence/import.log) 覆盖两个提示词版本、无效输入、聊天包装、文件读取、应用、重新加载、撤销及同步请求计数。[适配器](code/import/adapt.py) 在 Mac 承载同一 SwiftUI 视图，替换 UIKit、系统文件选择和同步服务接口。计数只代表发起调用。
- [分享测试](code/share/build.sh) 使用产品的卡片合成、地图请求与坐标转换，在 Mac 替换图片类型、SwiftData 和分享外壳，补偿 AppKit 纵轴原点。点击尿尿、喝水和隐私开关。另用可控状态注入无响应、重试与迟到结果。实测 MapKit 合成路线的 101 个点均在画布内，生成 1080 × 1440 位图。切回隐藏后与原隐藏图比较，各通道误差不超过 2/255。[选项](evidence/mac/controls.png) · [隐私图](evidence/mac/private.png) · [带打点](evidence/mac/private-all.png) · [无轨迹](evidence/mac/no-route.png)。包含真实底图的帧只存尺寸和散列。
- [首轮记录](evidence/earlier.log) 保留旧布局首按钮次序回归，修正为补齐开始操作时保留原顺序。早期 Mac 分享测试有断言中断，后续处理 AppKit 投影原点和渐变像素微差。[同一套末轮测试](evidence/share.log) 覆盖四种卡片、11 项开关、短路线、失败和重试。
- [网站](https://yuyun2000.github.io/dogwalk/theme.html) 在 320、390、710 和 1280 像素宽度验证剪贴板、低对比提示、排版及三种预设，13 个不同的 JSON 均通过产品解析器。[线上记录](evidence/web-live.log) · [支持与隐私页](evidence/support.log) · [商店配置检查](evidence/metadata.log)。素材哈希只核对原素材目录，未重新提交商店。

### 单轮 AI 导入

三轮均通过本机 OpenCode 2.5.1 的 standalone 模式调用 deepseek-official/deepseek-flash，每次独立发送提示词和[一条需求](evidence/models/requests.json)。不使用用户记录。离线指提示词包含规则，不要求 AI 打开网页。模型服务本身可能需要网络。

| 批次 | 实际结果 |
| --- | --- |
| [早期提示词](evidence/models/round-1/prompt.txt) | 初版解析 3/5。两个回复把紧凑显示字段写成列表，改进兼容和提示后 [原样复测 5/5](evidence/round-1.log)，其中一份只换颜色。 |
| [新版提示词](evidence/offline.txt) | [5/5 通过](evidence/round-2.log)，都有模块编排。 |
| 同一新版再次单轮测试 | [4/5 通过](evidence/round-3.log)，一次没有返回可用 JSON。 |

总计 15 次，14 份可用 JSON 分别在默认及已有定制布局上完成合并、存储回读和再导入。重放直接读取已存回答。最后一次缺失方案以无 JSON 文字代替，脚本核对预期报错，未发布模型工具输出。未复测豆包，不能把这一小批结果当作模型成功率。

### virtual-device validation · iOS Simulator

[首次运行](https://github.com/m5agent/dogwalk/actions/runs/49457872917) 使用 [原生源码](https://github.com/yuyun2000/dogwalk/tree/1dc68aec8f2c4583efeffec86bcb7d85ff1ead32)，与交付差异仅涉及说明、网站和 Python 工具。已将应用目录逐项与验证分支比对，只有验证分支多出工作流与 [驱动脚本](https://github.com/m5agent/dogwalk/blob/f2bb7bfeafaba98f7ba3827bc12ab5f29ee96b61/.github/walk-sim.sh)。

- Xcode 26.6，macos-26-intel。模拟器脚本从可用的 iOS 运行时中取版本排序最高的一台 iPhone，此次为 iOS 26.5，使用简体中文、隔离演示数据库和虚构散步。安装后启动八次，包含布局、地图分享、隐私分享、导入、狗狗、足迹、设置和首页。每次启动的首个超过 100 KiB 的帧都有字节数记录。隐藏标签用调试参数触发与菜单相同的操作处理函数，未自动点按系统菜单。
- 复测使用 Debug 的 --store-demo-fixtures，首页传入 --demo-theme=layout 和 --demo-hide-tabs。狗狗、足迹分别追加 --demo-screen=openDogs 或 --demo-screen=openFootprints。分享页用 --demo-screen=shareCard，另加 --demo-share-map 打开地图。预览生成后在隔离演示容器 Documents 写出 preview.png。完整参数、执行步骤、日志摘录与四个 Release 二进制散列见 [运行记录](evidence/ci-summary.json)。
- 首次运行的模拟器脚本成功结束。上传程序找到 10 个文件，共 8 帧截图和两个分享预览文件，但五次创建附件均超时，无法凭字节数确认画面。Release 构建通过，iPhone、手表和两个小组件的四个隐私清单均通过格式检查，未签名。
- [第二次运行](https://github.com/m5agent/dogwalk/actions/runs/49461224697) 尝试在编译前启动模拟器，构建步骤超过 21 分钟上限，后续截图跳过。仅记录超时，不归因为产品缺陷。两次未获分配的 ARM 队列任务已取消，没有用于判定结果。
- [第三次运行](https://github.com/m5agent/dogwalk/actions/runs/49464790774) 重新分开编译与启动。模拟器构建成功，执行页面操作时 GitHub 报告托管机失去连接，未返回附件。原因未定位。本轮没有可核查的 iPhone 图片，[图片清单](evidence/captures.json) 中 iOS 一栏留空。实际 iPhone 菜单点击、布局视觉和导出图验收为 PARTIAL，文中展示的页面均来自已标注的平台。

## 限制与回滚

本轮不验证真实 GPS、Apple Watch 配对、分享扩展接收图片、账号签名和商店审核。上架前按 [Apple 开发者协议附件 6](https://developer.apple.com/support/terms/apple-developer-program-license-agreement/) 复核地图署名与图片分发。默认隐藏不能防止从照片、备注或熟悉的路线轮廓推测位置。

在主题设置里可以撤销上次修改，或恢复默认布局。版本级回滚可在独立分支按[本轮差异](https://github.com/yuyun2000/dogwalk/compare/6670ce6985be952c5819ad00a63a46949f3a2af2...ffdec478117a43673fc96275b02ab47f6b53fe27) 从新到旧逐个 revert，验证旧版读取与底栏恢复。先导出需要的布局，旧版无法呈现新增外形。
