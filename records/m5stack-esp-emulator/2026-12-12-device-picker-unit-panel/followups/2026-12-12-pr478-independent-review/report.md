# PR #478 独立复核

在候选提交 `106ca3527ff19de534ed9c52e1f173654c911a24` 和基线 `8625f05da9f773eee2b310dafb075a540f759b0c` 上独立检查。测试使用 1440 × 900 与 390 × 844 Chromium、独立 Device Service 状态以及固定的 esp32sim CoreS3 运行时。重跑方式见下方。 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)

## 发现

1. **P2 · 系列裁切和键盘导航**。 `platform/web/public.css:266` 的两行横向滚动分组在桌面宽 190 px，内容宽 930 px。第一个「全部系列」完整，右侧 Cardputer 和 Paper 被截断，19 枚按钮只有 4 枚完整。激活 Core 后下一次 Tab 到 Stick，共 18 次 Tab 到首张设备卡。采用可见的换行布局或单个有标签的原生分组下拉，让键盘能直接到结果。
2. **P2 · 结果浏览和手机页面定位**。 `platform/web/public.css:252` 使桌面 50 张卡中只有 4 张在视口完全可见，手机仅 3 张。 `platform/web/public.js:1665` 对手机选择不再折叠设备库。相同 Core2 查询与 Enter 选择，390 px 手机设备画布由基线 y=405.5 下移到候选 y=794.3。桌面给选择器更宽的区域以容纳多列。手机上用户选定后折叠结果，把焦点交给设备摘要，并保留重新打开入口。
3. **P2 · Unit 会话状态重复且距离空白**。 `platform/web/unit-panel.js:410` 与 `platform/web/public-unit-assembly.js:204` 同时为 PORT.A Ultrasonic-I2C 显示「会话已挂载」与「接线草稿」。同次运行的 Unit API 返回 unavailable、available=false、空 properties。 `platform/web/unit-panel.js:531` 仍渲染空且禁用的「目标距离」。运行时每个端口保留一个明确的状态入口，把暂停编辑的配置放入折叠区。读回不可用时显示本地化状态，保留后端详情，避免填入默认值。
4. **P3 · 本地缩略图覆盖不足**。 `platform/web/public.js:1247` 仅消费设备详情的 shell.reference_image。50 张卡只有 14 个候选图片来源，其余默认图标，包括 Atom Echo、Atom Lite 和 Atom Matrix。模型库已有这些产品的 3D 模型。预先生成适量、同源、有许可和型号来源的缩略图，并让目录携带缩略图字段。冷加载观察到 45 次设备详情请求。
5. **计数属实**。 `platform/web/public.js:2756` 从设备目录 45 条加上模型目录的 5 个独有控制器条目，合计为页面显示的 50 条。当前服务可运行数量应继续由服务独立给出。可将 50 进一步说明为包含纯模型。

## 复测和边界

- 无搜索条件时点击 Core 或最后一个系列后，两个视口的页面 y 均保持为 0，首张设备卡完整显示。按芯片及多词、SKU 搜索和最近设备重选通过。拒绝本地存储权限时选择流程通过。设备与 Unit 文本测试标记按字面渲染。两路空状态和 Unit API 503 错误提示可见。页面无 JavaScript 异常，布局无页面级横向溢出，捕获的请求没有跨源。
- Virtual-device validation。通过界面导入 CoreS3 UIFlow2 v2.5.5，输入映像和运行映像 SHA-256 见 [run.json](run.json)。先在 PORT.A 挂载 Ultrasonic-I2C，并在取消 Wi-Fi 勾选后发送 network=null。后端确认为 GPIO 2/1 的挂载。停止后选择不连接 Unit，勾选 Wi-Fi 并重新启动。请求省略 network，运行会话无 Unit。两轮都出现 ROM 串口标记和 320 × 240 帧，停止前下载证据 ZIP 校验通过，停止后活动会话数归零且 Flash 已释放。首次脚本误要求界面状态行包含帧尺寸，引发验证脚本超时。该轮帧 API 返回 200，单独清理后用 PNG 尺寸复跑。
- `npm run --prefix platform/tests test:contracts` 使用 Node 22.23.5 通过。补丁空白检查及 `python3 platform/tools/check_pr_scope.py --base HEAD^ --head HEAD` 通过。GitHub 两项检查通过。
- 复现步骤。在隔离状态目录启动候选 Device Service，在上述视口打开首页。点击 Core 与最后一个系列并检查 viewport y、列表第一个卡片边界、分组宽度和完整卡片数。从 Core 按 Tab 到第一张卡。搜索 Core2 后按 Enter，对比基线设备画布 y。连接候选服务后在 PORT.A 选择 Ultrasonic-I2C，选择本地文件上传并按上述顺序运行，检查会话和 Units API、串口、帧以及停止状态。
- 物理硬件、浏览器 WASM 固件执行、来宾 Unit 测距和 Wi-Fi 关联未执行。保留截图及会话证据摘要，未公开原始设备图像。检查结束后关闭候选与基线服务并清理临时文件。

**结论。修复后合并。** 修复分组发现性和键盘路径、桌面结果浏览及手机选定定位。补全已有模型的缩略图，整理 Unit 当前状态并明确不可用读回。
