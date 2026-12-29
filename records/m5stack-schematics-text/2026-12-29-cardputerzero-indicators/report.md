# CardputerZero 状态指示和应用安装路径

## 图纸与描述

对照 V0.6.1 的 10 份源图片、V1.0 的第 3、5、6 页及状态图。LED1 和 LED2 接 U1 充电指示电路。U1 名为 LED3 的引脚和位号 LED3 应分开。红色 LED3 经 R73 到 Status_LED。绿色 LED4 接 USB_SW。历史输入与清单的字节差异可用 CRLF 换行复现，未改指纹。首次发布缺少附件清单，重新按原图获取并逐张校验后重试。两份镜像一致，再次发布无变化。[生成结果](evidence/render.json)保留其余待审计数。

## 复核

在隔离系统分别装入两版文档，将[六组词](evidence/search.json)交给同一套证据分段逻辑，检查全部关键词是否出现在同一段。七个候选分支模拟合并后重新执行，逐字节一致。两边 22 项单测均通过。三语产品和操作说明共六页由 Chrome 打开，Linux 虚拟机回读相同的 Markdown。[输入与页面摘要](evidence/pages.json)含提交。

在 [应用模板](https://github.com/CardputerZero/Template/tree/2a06e5e8bb23d349b5751f071fde2d43f556d9f9)中确认 cp0-cross-package 预设。隔离环境以最小程序替代图形应用入口，使用原打包模块生成 arm64 Debian 包，以 dpkg-deb 解包并按桌面项查找图标和执行程序。[返回标记](evidence/package.json)为 APP_LAUNCH_OK。没有执行整个交叉编译工具链、商店发布或实体设备安装。未检查实物光色、充电和通断。未刷新线上索引。可分别撤回两个仓库的提交。
