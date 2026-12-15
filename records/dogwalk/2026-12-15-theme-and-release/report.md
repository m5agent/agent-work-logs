# 带狗去 · 产品复审与上架清单

2026 年 12 月 15 日　·　[复审起点 91ca050](https://github.com/yuyun2000/dogwalk/tree/91ca0501f75447b48c494fce29c1370b23c7f452)　→　[主线交付 6670ce6](https://github.com/yuyun2000/dogwalk/tree/6670ce6985be952c5819ad00a63a46949f3a2af2)

**建议准备小范围 TestFlight 验收，暂缓公开上架。** 散步记录、足迹、训练补录和备份的主要流程已可测试。影响发版判断的关键是签名环境下的数据边界、手机手表断连后的记录一致性，以及商店素材是否与当前版本相符。

## 01　这次改了什么

| 使用场景 | 原先的问题 | 现在的表现 |
| --- | --- | --- |
| 从遛狗切换到设置 | 系统列表和表单盖住主题背景，其他详情页只取了纯色 | 19 个表单、10 个列表统一使用主题画布和卡片色。足迹、狗狗、统计、编辑页和导入页沿用背景、渐变与字体。地图、照片和可打印的就诊摘要保留独立底色 |
| 想换配色 | 旧提示词连同当前配置一起复制，简报示例还漏了两个必填字段 | 214 个字符的提示词内置配色示例和[在线指南](https://yuyun2000.github.io/dogwalk/theme.html)。只需加一个风格词，也可按需调整手机和手表布局 |
| 粘贴 AI 回复 | 中文标点可能解析失败，未知按钮可能被映射为“开始遛狗” | 可粘贴整段回复和代码块。错误指出字段或行号，多个有效方案要求只选一份。先预览再应用，支持撤销。自动 Agent 目录权限不变 |
| 手表第三页 | 列表占用扫读空间，连接状态容易被理解成已同步 | 顶部显示狗名，中间并列心率和轨迹点。底部只保留“iPhone 已连接”“手表记录”或“待传 N 条”。有积压优先显示数量，点开查看说明和重试 |
| 从备份换机 | 普通记录先同步到新机时，重复判定阻止补回本机关联 | 完整备份确认页新增默认关闭的补回选项。仅匹配同一次散步的缺失关联，已有数据和冲突不覆盖 |

[源码清点](evidence/surfaces.txt)覆盖应用自绘页面的表单和列表，实际截图覆盖主要入口。系统选择器、授权弹窗、地图底图和导出图像保留独立样式。

## 02　AI 导入怎么用

1. 打开「设置 → 外观主题与 AI 界面定制」，复制提示词，在末尾加一个词，例如“森林”。无需把自己的配置、健康数据或位置发给 AI。
2. 复制整段回复，在「粘贴并预览」中点击「粘贴 AI 回复」。预览后再点「应用此主题」。有误时可以改字段，也可以直接试用示例。
3. 不想用 AI 时，打开[调色板](https://yuyun2000.github.io/dogwalk/theme.html#play)，任选预设或自行调色，再复制进 App。只改强调色可直接粘贴下面这一行。

~~~json
{"accent":"#14735F"}
~~~

**实测 8 轮独立对话。** 使用本机 OpenCode 2.5.1 的 DeepSeek Flash 模型入口。每轮只发同一段 App 提示词和一个风格词，不续聊，不手工整理回复。前六次在指南上线前运行，后两次工具记录显示成功读取了指南。八份回复均逐字通过真实解析器、落盘重读、四个主要颜色核对以及撤销，保留了首页模块、导航与手表布局。[提示词与原始输出](evidence/palette/) · [模型调用摘要](evidence/palette/session-summary.txt) · [回放结果](evidence/palette.log)

| 词 | 实际输出主题 | 词 | 实际输出主题 |
| --- | --- | --- | --- |
| 薄荷 | 海盐薄荷 | 奶茶 | 焦糖奶茶 |
| 赛博 | 赛博霓虹，深色 | 星空 | 星夜，浅色 |
| 樱花 | 樱花 | 敦煌 | 敦煌赭红 |
| 森林 | 林间晨雾 | 极夜 | 极夜，深色 |

没有取得之前豆包失败的两段原文，无法确认当时出错的确切字段。旧版可复现的是提示词简报缺字段、简版不识别和全角标点失败。新旧对照还覆盖非法动作和颜色。模型生成的颜色是否符合偏好仍由用户预览决定。[修复前](evidence/before.txt) · [修复后](evidence/after.txt)

**对比度补测。** 将原配色和八份 AI 回复分别套入四种预设与两种系统外观，共 72 组。星夜 Ultra 导入浅色配色时，有 12 组会继承深色背景下的浅灰说明文字。修复后，说明文字与画布的最低对比度由 2.25∶1 提至 5.49∶1，与卡片的最低对比度由 2.41∶1 提至 5.88∶1。未导入时星夜 Ultra 仍保持深色。测试基于指定纯色组合，不能覆盖所有渐变、图片或未来输入。[修复前](evidence/contrast-before.csv) · [修复后](evidence/contrast.csv) · [最小值](evidence/contrast-summary.txt)

页面实测还发现一次应用发出两次同步请求，且快速编辑后点空剪贴板可能被延迟解析覆盖。最终版本在父页面集中处理同步，延迟解析保留后续错误。同一设计者只改主色时，应用和撤销各发一次请求。[中间版观测](evidence/import-ui/before/observation.log) · [最终版点击回放](evidence/import-ui/verify.log)

## 03　上一轮修复再检查

- [#1 健康数据隔离](https://github.com/yuyun2000/dogwalk/issues/1#issuecomment-7720109779) 已有双库和迁移的模拟验证。本轮在 macOS SwiftData 最小模型中复现，5 MB 路线被存为外置文件后，旧代码只给主库及附属数据库文件设置了排除标志。现给健康库专属目录加标志，旧库升级、重启和新库写入的外置样本都继承了标志。系统云备份端仍需签名设备复核。[外置文件观测](evidence/storage.txt)
- [#2 手表离线结束](https://github.com/yuyun2000/dogwalk/issues/2#issuecomment-7720111978) 已关闭，作者的说明仍注明缺少实体配对验收。本轮验证了展示和交互，无法据此推断文件最终送达。另修正“不写入 Apple 健康”仍请求授权的行为，三种模式的健康请求计数从 1/1/1 变为 0/1/1，位置申请保持不变。iCloud 账号可用也不再显示为正在同步。[状态测试](evidence/status.txt)
- [#3 大备份](https://github.com/yuyun2000/dogwalk/issues/3#issuecomment-7720110914) 已有 104 MiB 媒体的模拟器记录，未重做低内存真机压测。本轮验证 v1 JSON 和 v2 ZIP 在普通记录先到的恢复次序。选择补回后新增散步数为 0，补回关联数为 1，再次导入补回 0。默认关闭、冲突、预览后删除等 14 类边界均通过，.dogwalk 文件类型声明也已兼容两种内容。[恢复与点击结果](evidence/transfer-all.txt)
- **足迹与旅行**　手机、手表、健康补录三条合成记录的本地统计从 1 座城市、1.5 公里纠正为 2 座城市、4 公里。仅有健康补录时不再推荐写入云端旅行。已有旧旅行没有自动修改。[前后对照](evidence/footprint.txt)
- **天气与隐私提示**　实时天气取不到来源链接时不展示新观测，恢复后带上署名。相册授权、云同步、导出隐私和健康训练说明按实际行为改写。移除了有氧适能测量结果的保证。[天气替身测试](evidence/weather.log) · [Apple Weather 署名要求](https://developer.apple.com/weatherkit/)

## 04　上架还差哪些工作

| 顺序 | 负责人 | 验收条件 |
| --- | --- | --- |
| P0 · 签名与生产环境 | 项目所有者、发布工程 | 确认手机、手表与两个 Widget 的签名、App Group、HealthKit、WeatherKit、CloudKit 容器和推送配置。对照签名包确认实际权限，检查生产库 schema。在 TestFlight 两台设备间验证增量同步与换机恢复 |
| P0 · 数据与配对 | iOS / watchOS 测试 | 普通记录先同步，再恢复完整备份。关闭时不补，开启只补一次，CloudKit 不出现健康补录、训练标识和心率。真表断开、结束、重连后只有一次散步，手机退出镜像，无重复事件。重启和短时放弃也要覆盖 |
| P0 · 体验回归 | 测试 | 锁屏后台散步、拒绝定位和健康权限、弱网、手表无手机、低内存大包恢复、从旧版原库升级。检查真实天气署名和链接。验证家附近路线分享遮挡。用测试账号和合成资料 |
| P0 · 商店信息 | 发布负责人 | 用最终归档包审核隐私报告与用途说明。复核 App 隐私标签、年龄分级、出口合规、审核联系信息和演示步骤。当前计划含中国大陆，核对备案及元数据匹配。工程为 1.0 (1)，上传前核对构建号、支持与隐私链接 |
| P0 · 更新素材 | 设计、发布负责人 | 现有 15 张 PNG 尺寸、哈希和不透明度通过，内容早于此次改版。重截主题页、手表第三页和受文案变动影响的统计页，去掉旧有氧适能承诺。最终截图不得包含权限弹窗、私人位置或账号信息 |
| P1 · 验收后放量 | 产品、开发 | 先让少量家庭走完首次开遛、锁屏、离线、结束、回看、分享和换机。记录掉点、误触、重复记录和耗电，再决定放量。无需为此加入追踪 SDK |

**本轮新增候选图**　使用模拟器截图和项目模板生成了 4 张 6.3 英寸 iPhone 图，涵盖狗狗、统计、主题、导入。仅供选用，未替换项目商店素材。首页在 9:41 的状态栏下显示“夜深了”，进行中页面的演示路线穿过水面。出图前需协调演示时间和路线。[候选预览](evidence/candidate-contact.png) · [图像清单](evidence/candidate-art.json) · [生成脚本](code/candidate-art.sh)

**审核依据**　项目的最低系统为 iOS 26 和 watchOS 26。Apple 当前上传要求是 Xcode 26 或以上及相应 26 代或更新 SDK，部署目标与上传用 SDK 是两项独立设置。最终需上传签名归档并以 App Store Connect 实际处理结果为准。[Apple 上传要求](https://developer.apple.com/support/upcoming-requirements/) · [审核指南 2.1、5.1.3](https://developer.apple.com/app-store/review/guidelines/) · [生产环境 schema](https://developer.apple.com/documentation/cloudkit/deploying-an-icloud-container-s-schema)

**商店材料**　关键词从 104 字节减到 93 字节，在线隐私、支持、指南可访问。iPhone 1320×2868、1206×2622 和手表 422×514 的旧截图检查只是格式核验。[工程配置](https://github.com/yuyun2000/dogwalk/blob/6670ce6985be952c5819ad00a63a46949f3a2af2/DogWalk.xcodeproj/project.pbxproj)与[拟发行地区](https://github.com/yuyun2000/dogwalk/blob/6670ce6985be952c5819ad00a63a46949f3a2af2/docs/store-metadata.json)已核对。未登录 App Store Connect 或提交审核，备案及合同状态未知。[材料核验](evidence/metadata.log) · [关键词限制](https://developer.apple.com/help/app-store-connect/reference/app-information/platform-version-information) · [截图规格](https://developer.apple.com/help/app-store-connect/reference/app-information/screenshot-specifications/) · [隐私标签](https://developer.apple.com/app-store/app-privacy-details/) · [必要原因 API](https://developer.apple.com/documentation/bundleresources/describing-use-of-required-reason-api) · [中国大陆发行](https://developer.apple.com/help/app-store-connect/manage-compliance-information/view-china-mainland-compliance-information)

## 05　下一版值得做什么

1. **记录结束后给一个明确回执。** 手机显示本次保存时长、里程和事件数。手表区分“保存在手表”“等待手机接收”和“手机已入库”。最后一种需要持久化后的回执，不能从连接状态推断。断连重试后仍只有一条记录。
2. **让恢复结果可核对。** 完成页分别列新增、重复、补回和跳过原因。上一次成功备份的时间、内容与位置单独显示，避免用户把 iCloud 账号可用等同于完整备份。
3. **先做轻量家庭交接。** 复用现有遛狗人和分享机制，生成不带路线的交接摘要，包含上次出门、排泄和下一次提醒。多人异账号协作再评估邀请、撤销、冲突和权限成本。[DogLog](https://www.doglogapp.com/) 已把家庭成员与代遛者协同作为重点。
4. **保留本机优先的差异。** 利用已有的隐藏位置、抽象轨迹与同图预览，在散步结束时提供一个更明显的“仅摘要”入口。路线采集和实时追踪是不同场景，[Tractive 的步行记录说明](https://help.tractive.com/hc/en-us/articles/14932449187858-How-to-record-walks-with-your-dog)也区分了手机路线和追踪器。建议优先保证离线可靠性和跨端可理解性。

## 06　验证范围与复现

- **PASS · hardware validation**　Apple Silicon Mac，macOS 26.5.1，Swift 6.3.3。运行[44 项 Swift 测试](evidence/swift.log)和[7 项 Python 测试](evidence/python.log)。原生 macOS SwiftUI 宿主运行生产界面与真实按钮，用测试数据替代 UIKit 剪贴板、文件选择器、部分持久化和同步服务。手表页在 148、180、192 点宽的替代窗口运行，点击打开详情、重试、关闭均有观测。[手表交互](evidence/watch.log) · [小屏待传](evidence/watch/narrow-pending.png)
- **PASS · 网页**　通过 Chrome 访问[在线指南](https://yuyun2000.github.io/dogwalk/theme.html)，核对 GitHub Pages 的 9 个文件与原始文件字节。320、390、710、1280 四档宽度测试切换色板、手动调色、低对比提醒、剪贴板与页面宽度。网页输出的 7 份不同 JSON 均可导入。最终主线的 Pages 构建完成后，用[字节检查脚本](code/verify-pages.py)再次核对 9 个文件。首次检查未等待样式加载，记录 943 像素；独立冷加载实测 320 像素。改为等待两个样式表和控件就绪后通过。[页面结果](evidence/guide-live.log) · [字节校验](evidence/site.log) · [支持与隐私页](evidence/mobile.log)
- **PASS · virtual-device validation**　[首轮模拟器](https://github.com/m5agent/dogwalk/actions/runs/49445505243) 使用 5d7ff74，Xcode 26.6，iOS 与 watchOS 26.5。手表 416×496 的[控制](evidence/mobile/watch-controls.png)、[事件](evidence/mobile/watch-active.png)、[第三页](evidence/mobile/watch-status.png)和[详情](evidence/mobile/watch-details.png)均有画面。首轮手表详情与手机设置截图早于训练文案调整。第三页的“已连接”来自模拟状态，点按与重试另用前述 Mac 宿主验证。
- **PARTIAL · 首轮手机**　iPhone 模拟器 1206×2622，[浅色设置](evidence/mobile/settings-return.png)边缘为 #FAF6EE，卡片 #FFFDF9，[深色设置](evidence/mobile/dark.png)为 #151916 与 #1F2621。[抹茶设置](evidence/mobile/matcha.png)保留渐变。固定等 10 秒时，首页、足迹、狗狗三帧主体全白，另两帧停在首页。保留[第一轮采样](evidence/pixels.log)，未把这五帧视为目标页验收。
- **PASS · virtual-device validation**　[手机复测](https://github.com/m5agent/dogwalk/actions/runs/49447774533)改为等待有效首帧后再等 8 秒，逐张确认[遛狗](evidence/final-phone/home.png)、[足迹](evidence/final-phone/footprints.png)、[狗狗](evidence/final-phone/dogs.png)、[设置](evidence/final-phone/settings.png)、[主题](evidence/final-phone/theme.png)、[导入](evidence/final-phone/import.png)、[统计](evidence/final-phone/stats.png)、[进行中](evidence/final-phone/active.png)八个目标。设置页画布和卡片分别为 #FAF6EE、#FFFDF9。[复测采样](evidence/pixels-retry.log)取自 21b17b1，之后仅改星夜 Ultra 导入浅色配色的分支，另用 Mac 验证。
- **PASS · 无签名构建**　[最终提交 6670ce6 的 Release 测试](https://github.com/m5agent/dogwalk/actions/runs/49448287481)使用 Xcode 26.6 (17F113)、iOS 和 watchOS 26.5 SDK。手机、手表和两个小组件均生成可执行文件，四份隐私清单通过 plutil 语法检查。仅在测试分支添加工作流，逐次核对 .github 以外的源码一致。无签名编译不覆盖权限配置、隐私申报内容或商店处理。[源码版本、构建参数、二进制 SHA-256 与截图包摘要](evidence/ci-summary.json)
- **NOT RUN**　未取得原豆包会话。未以个人资料连接真实 Apple 健康、私有 CloudKit 和手表配对链路，未做低内存 iPhone 峰值、真实天气请求、签名归档、TestFlight 上传和商店送审。项目旧 Issue 中的实测为原作者记录，本次未重新执行其全部步骤。

### 本地重放

使用包含复审起点历史的完整 Git 仓库，切到 [6670ce6](https://github.com/yuyun2000/dogwalk/commit/6670ce6985be952c5819ad00a63a46949f3a2af2)。Mac 安装 Command Line Tools、Python 3、Node.js、Playwright 与 Chrome 后，从本记录目录执行以下命令。测试只重放已保存的模型回复，不产生在线模型调用。[全套重放](evidence/replay.log)

~~~sh
bash code/run.sh PATH_TO_DOGWALK OUTPUT_DIRECTORY
~~~

另可单独运行 `python3 code/verify-pages.py PATH_TO_DOGWALK`。这一步访问公开站点，后续站点内容变更时与本次源码的字节比较可能不同。

如需回退，请以 [9 项提交的差异](https://github.com/yuyun2000/dogwalk/compare/91ca0501f75447b48c494fce29c1370b23c7f452...6670ce6985be952c5819ad00a63a46949f3a2af2)为范围，按相反顺序撤销所需变更并重新验证。页面改动可单独回退。已有的数据库和备份文件不要删除。撤回代码不会自动删除用户已经选择补回的本机关联。
