# DogWalk 首页编排、隐藏页面与分享地图

- 日期 2026-12-15
- 结果 PARTIAL，Mac 上完成首页操作与分享图测试，iPhone 原图、第三方发送和签名真机尚未验证
- 工作类型 code_change
- 来源 [变更前版本](https://github.com/yuyun2000/dogwalk/tree/6670ce6985be952c5819ad00a63a46949f3a2af2) 的首页可达性、布局导入和分享卡需求
- 版本 [交付源码](https://github.com/yuyun2000/dogwalk/tree/ffdec478117a43673fc96275b02ab47f6b53fe27) · [完整差异](https://github.com/yuyun2000/dogwalk/compare/6670ce6985be952c5819ad00a63a46949f3a2af2...ffdec478117a43673fc96275b02ab47f6b53fe27)
- 环境 macOS 26.5.1，Swift 6.3.3，Chrome 159，Xcode 模拟器和合成散步数据

## 结论

可以通过一个 JSON 对象安排首页的组件、按钮和底栏。默认从设置进入主题编辑，已隐藏的页面仍可从「更多」打开。分享卡按所选字段生成，有效轨迹可按需请求 Apple 地图，默认隐藏地点。

## 关键证据

- [模拟器运行与构建](evidence/ci-summary.json) 和 [帧摘要](evidence/captures.json)
- [在线指南](https://yuyun2000.github.io/dogwalk/theme.html) 与 [发布后逐文件比对](evidence/site.log)
- [首页点击与八组导航状态](evidence/dashboard.log)、[导入与撤销](evidence/import.log) 和 [分享图测试](evidence/share.log)
- [首轮问题](evidence/earlier.log) 与 [最新完整提示词](evidence/offline.txt)

## 文件

[报告](report.md) · [执行记录](run.json) · [证据](evidence) · [复测脚本](code)。补丁放在上方完整差异链接，源仓库保留独立提交。

## 未覆盖项

iPhone 模拟器首轮执行成功，但附件上传超时，后续构建超时或测试机失联，无法确认屏幕内容。没有签名手机、手表配对或外部分享接收端测试。真实地点、照片或备注不进入本记录。地图署名和对外分发条件需发布前复核。
