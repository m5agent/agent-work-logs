# Device Service 设备选择与 Unit 接线验收

基线为 8625f05da9f773eee2b310dafb075a540f759b0c，候选为 106ca3527ff19de534ed9c52e1f173654c911a24。 [源代码比较](https://github.com/m5agent/m5stack-esp-emulator/compare/8625f05da9f773eee2b310dafb075a540f759b0c...106ca3527ff19de534ed9c52e1f173654c911a24)

## 根因与修复

旧版系列按钮将焦点放在目标组标题并调用 scrollIntoView。目标标题位于有独立纵向滚动和高度上限的设备列表中。浏览器滚动列表和外层页面以露出标题，组内首项可能仍在列表底边之下。1440 × 900 复现中页面从 0 滚到 400 px，首项上边缘为 903.98 px。390 × 844 复现中列表内部从 0 滚到 3044 px，首项上边缘为 845.69 px。

候选将系列按钮改作筛选，在按钮下重新绘制设备卡片。列表重置后，仅在首项将被视口裁切时把首项滚入视图。已选设备随列表筛选置顶或单独显示。搜索覆盖名称、芯片、系列与 SKU，最近五个设备由浏览器存储。图片和能力标识采用现有目录数据。候选桌面和手机的同一系列点击后页面均保留 y=0，首项分别完整显示到 y=731.17 和 y=738.42。

Unit 按主机端口显示颜色、GPIO、协议、地址和会话状态。离线选项显示为接线草稿。运行结构采用服务报告的会话附件。当前 esp32sim 后端通过 Unit 状态端点报告实时属性不可用，页面仍显示该原因。

## 复现

1. 分别以基线与候选源码启动独立 Device Service，浏览器载入根路径与 CoreS3。基线点击最后一个系列，比较页面纵向滚动、设备列表内部滚动及首项边界。
2. 用 Chromium 在 1440 × 900 和 390 × 844 重做，校验首卡可见、Cardputer 与 ESP32-S3 组合搜索、键盘激活、重新加载后的最近设备及 Unit 空白端口。320 px 下阻断浏览器存储验证降级。阻断候选的 Unit 目录请求验证错误文字。
3. 在候选页面选择 Ultrasonic-I2C 的 PORT.A，上传官方 CoreS3 UIFlow2 v2.5.5 合并镜像，然后点击开始运行。检查会话附件、PORT.A、I2C 地址 0x57 和 GPIO 2/1。读取同一会话的串口、屏幕帧及证据 ZIP。通过界面停止后检查终态、Flash 释放和零活动会话。
4. 用 Node 22.23.5 执行 npm run --prefix platform/tests test:contracts。用 Python 3.12.14 执行 python3 -m unittest discover -s platform/tests -p 'test_public_site.py'、同命令的 test_unit_runtime.py 和全套 test_*.py。环境设置 PYTHONPATH=platform/tools。另跑四项目录验证器、git diff --check 和 check_pr_scope.py --base origin/main --head HEAD。

## 结果

- PASS，virtual-device validation。会话返回 Ultrasonic-I2C 附件和接线。串口为 ESP-ROM:esp32s3-20210327。帧为 320 × 240，包含 579 种颜色，SHA-256 为 f8ea47fb170ff96e7808abc6e199345dd6e2351bddc016ecf44c445be1f0e2b1。会话已停且 Flash 已释放。
- PASS，Node contracts 和受影响 Python 测试 57 项。全套 Python 2,702 项，跳过 11 项，用时 232.320 秒。运行覆盖、外设目录、配置档、项目快照、Git diff 与 PR 范围检查通过。
- FAIL，额外运行的现有 workbench 浏览器套件在 AtomS3 Lite 的 Unit 状态中期待“运行能力待确认”，基线与候选实际返回“本机未接入”。Unit panel 浏览器套件的 PIR 搜索期待 2 个选项，当前目录包括 PIR 与 TMOS PIR，基线与候选均返回 3。新增的系列筛选、焦点与接线草稿检查在 workbench 套件到达旧断言前已执行。
- 首轮候选已取得真实帧和附件，但浏览器测试采集到空的 ZIP 响应体。复测在停止前通过独立 HTTP 读取取得通过 CRC 检查的 ZIP。截图只保存在本地，归档保留名称和内容哈希。

## 未执行与回滚

真机、来宾 Unit 采样、完整外设矩阵及浏览器 WASM 固件执行均未运行。原工作台未提供深色主题。变更范围为工作台静态资源及浏览器测试。恢复基线可回滚 UI。
