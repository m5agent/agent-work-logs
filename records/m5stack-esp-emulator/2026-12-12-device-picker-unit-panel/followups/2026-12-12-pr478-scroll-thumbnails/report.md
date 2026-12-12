# PR #478 选择器滚动与缩略图复测

基线 1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35，候选 6673beba5fdd83d7a53880c90b8387a2589e3896。 [源码比较](https://github.com/m5agent/m5stack-esp-emulator/compare/1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35...6673beba5fdd83d7a53880c90b8387a2589e3896)

## 浏览器结果

- 在 390 × 844 用复核使用的五条最近设备重现。切到「其他」在旧版对首张卡片调用 scrollIntoView，浏览器也滚动了外层文档，页面 scrollY 从 0 移到 4。候选保持 0，已偏移的结果列表从 172 回到 0，首卡底边在 y=842.2，视口内完整。另从页面 y=101 切换分组，页面仍为 y=101。
- 1440 × 900 在连接候选 Device Service 后，首屏显示 8 张完整卡片。390 × 844 默认筛选有 3 张完整卡片，选中 Core2 后画布 y=405.5，焦点回到更换设备入口。
- 两种视口都测得 56 × 56 px 缩略图框。现有源图为 144 × 144 px，44 张源 WebP 单张 1306–4404 bytes，共 100286 bytes。运行 node platform/tools/render_device_thumbnails.mjs 后逐文件比较一致。

## 验证

- Node 22.23.5 执行 npm run --prefix platform/tests test:contracts 通过。Python 3.12.14 执行 test_camera_dvp_order_patch.py 和 test_public_site.py，分别通过 1 项和 20 项。全量 Python 2703 项，跳过 11 项，耗时 243.275 秒。四项验证器、git diff --check 和 PR 范围检查通过。
- 新增的移动端回归先通过。可选 Workbench 浏览器套件随后仍在已经复现的 AtomS3 Lite 能力文案断言失败。
- 上一轮 GitHub 的相机基线 case 6 超过 5 秒。本机基线 0.0023 秒内产生预期断言退出，修复侧 0.00198 秒通过。夹具和超时值保持原样。 [历史 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48917553509/job/150448241549)
- 候选 GitHub CI 状态为 platform-contracts pending, network-namespace-policy pending。
- Virtual-device validation。候选工作台以 CoreS3 UIFlow2 v2.5.5 建会话，PORT.A 附件为 Ultrasonic-I2C。串口为 ESP-ROM:esp32s3-20210327，运行时 97e7279cff7cd802bd469f2a207a80d252a8adba。320 × 240 帧有 106 种颜色，停止前下载的证据 ZIP 通过 CRC 检查。停止后活动会话、租约和可变 Flash 均已释放。

截图只保留在本地，证据摘要记录文件名、大小和 SHA-256。真机、来宾测距、浏览器 WASM 固件和全设备矩阵未运行。
