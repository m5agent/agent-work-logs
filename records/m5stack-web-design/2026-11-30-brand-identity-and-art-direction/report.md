# M5Stack Web Design 品牌识别与页面编排复核

## 背景

2.0.1 的文档示例仍使用文字拼成的标志占位，另外两份示例用品牌文字代替图形。三个 head 均未声明 favicon。此次从活跃 Skill Hub 下载 2.0.1，与本机和上次发布包逐字节比较 23 个文件，三者一致。以下载包为起点补齐品牌和版式。

## 改动

- 复用官网实际页头横版 SVG、官网 ICO、Brand Kit 横版白色 SVG。官网页脚没有标志，示例中的白色标志用于演示品牌规范支持的暗底适配。项目身份指南涵盖独立 head、路径前缀、深层路由、缓存、主屏幕图标和分享卡片。
- 从 M5Stack 源码继续提取手机阅读顺序、摄影阅读面、主题导航的 URL 状态、配对图标、时间线和真实硬件轮廓的动效用法。源码和新页面规则均在技能参考中定位。
- Apple 首页提供单主角到并列专题的节奏参考。日本 iPhone 页提供章节入口与大图产品舞台的分工。日本 Watch 页提供一致尺度、对齐信息和渐进揭示的参考。 [Apple 首页](https://www.apple.com/) · [iPhone](https://www.apple.com/jp/iphone/) · [Watch](https://www.apple.com/jp/watch/)
- 营销示例提供有明确名称的部件选择、可暂停的展示和分别服务开发者与企业的照片路径。图片在固定区域内悬停反馈，触屏和键盘保留同一入口。文档示例的正文提示使用可正常换行的行内排版。

官方资产和视觉规则参照公开品牌规范。 [M5Stack Brand Guidelines](https://m5stack.com/brand-guidelines)

## 验证与复现

在技能所在目录用静态 HTTP 服务器托管其上一级目录，从相对挂载路径打开 `examples/landing/index.html`、`examples/dashboard/index.html` 和 `examples/docs/index.html`。用新建浏览器配置或 DevTools 观察嵌套 favicon 请求及标签页选择。Chrome 配置资料中可查三个页面到 ICO 的映射与解码位图。

分别设 1440、1024、768、390、320px 视口。测试三种部件、连续激活、鼠标和触屏、键盘菜单、Escape 与焦点回归。开启减少动态效果后验证菜单、手动切换和文档锚点。切断图片请求后再执行手动切换。同步设备数据时检查筛选、焦点和滚动，使用 `?state=error` 检查失败重试。

运行 `python3 scripts/audit_tokens.py . --all --strict`。归档里的证据 JSON 记录版本、可见结果、尺寸与文件摘要。

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| review | `PASS` | 三个官方资产的文件 SHA-256 与来源匹配 |
| transport | `PASS` | 嵌套路径实际请求并加载 favicon，浏览器保存 16×16 和 32×32 位图 |
| data_behavior | `PASS` | 有名称的部件控件、面板和状态同步，控制台筛选与失败重试通过 |
| visual_or_physical | `PASS` | 浏览器虚拟设备 Web 验证，三示例在五档宽度运行，品牌比例、窄屏菜单、场景图片与减少动态效果通过 |
| delivery | `PASS` | Hub 列表与详情确认，下载的 27 个文件与本机逐字节对应。下载包在嵌套挂载重新验证 favicon |

## 边界与回滚

适用于已验证的 Chromium 页面、输入和示例数据。本轮没有执行 Safari、Firefox、实体手机、主屏幕图标、PWA 或轻量模型生成对照。保留本次下载的 2.0.1 原包和发布备份。需要回滚时走同一技能发布流程，恢复原包后回读并重复验证。
