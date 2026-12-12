# PR #478 复核修正版验收

在复核的 106ca3527ff19de534ed9c52e1f173654c911a24 上修正并验证候选 1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35。 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)

## 浏览器与资源

- 1440 × 900 的设备区为双列，有 8 张完整设备卡。19 个分组选项（含全部）均可见，系列按钮支持方向键，Enter 后一次 Tab 到首张设备卡。
- 390 × 844 用原生选择器显示各系列。选择 Core2 后折叠列表并聚焦摘要。基线画布 y≈405.5 px，复核前候选 y≈794.3 px，本轮 y=405.5 px。触发旧跳转的最后一个系列在两种宽度均保持页面 y=0。搜索、最近设备、无结果、拒绝浏览器存储和 Unit 目录 HTTP 503 均覆盖。
- 44 张同源 WebP，14 张既有产品照片及 30 张固定模型离线渲染。单张 1306–4404 bytes，共 100286 bytes。两次生成的文件与 SHA-256 一致。冷加载详情请求从 45 次降到 1 次，缩略图按浏览器视口延迟读取。六款缺少本地照片和模型的设备保留图标。
- 模型来源 b9351686340cdfa1a63111663a8effe147fdab27。 [生成器与重建步骤](https://github.com/m5agent/m5stack-esp-emulator/blob/1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35/platform/web/assets/device-thumbnails/README.md)

## 虚拟设备

通过候选首页上传官方 CoreS3 UIFlow2 v2.5.5。先装配 Ultrasonic-I2C 到 PORT.A（0x57，GPIO 2/1）并运行，再停止、清除接线、启动空配置。两轮均检查后端会话、启动串口、实际 320 × 240 RGB 帧和停止前导出的 ZIP。两份 ZIP 均通过 CRC 验证，停止后租约释放、Flash 未保留、活动会话数为 0。

挂载时界面只展示一个会话挂载标识，接线编辑器折叠在「停止后编辑接线」。状态返回 available=false 和空 properties 时显示「当前会话无法读取目标距离」。断开组合重启后，后端没有 Unit 附件。两轮的网络参数分别为 null 和省略。实际 Wi-Fi 关联及传感器物理测距均未验证。

- 同一运行时 97e7279cff7cd802bd469f2a207a80d252a8adba。启动标记 ESP-ROM:esp32s3-20210327。
- 挂载帧 SHA-256 2a7a94303dbc731b69c884242a6b81b8e452d608135cd93674ed5de50f463abf，断开帧 SHA-256 b8465a2411ede1184c930499243c66cd3e49f856a80a078d1138855c788ffd96。
- 首次挂载验证发现草稿仍展开，保留为失败。修复锁定时的折叠逻辑后，测试脚本的摘要选择器又误匹配内层摘要。将选择器限定到直接子元素后挂载通过。断开重启的第一张帧仍为空白，保留该次结果并单独重跑断开，等待来宾产生非均匀画面。

## 检查

- Node 22.23.5 的 npm run --prefix platform/tests test:contracts 通过，使用 CI 指定的 Playwright Chromium。
- Python 3.12.14 用 PYTHONPATH=platform/tools 运行 unittest discover，test_public_site.py 20 项、test_unit_runtime.py 38 项通过。全量 2703 项，跳过 11 项，用时 243.162 秒。
- runtime_coverage、peripheral_catalog、qemu_profiles、project_snapshot 四项检查通过。git diff --check 及 check_pr_scope.py 通过。
- 两个额外浏览器套件保留已知失败。Workbench 的 AtomS3 Lite 旧文案断言和 Unit 面板的 PIR 旧目录计数断言在原基线已复现。首轮 Node audio 检查使用系统 Chrome 时未在截止时间读到波形，使用 CI 浏览器后该检查通过。
- 截图保持在本地忽略区。脱敏记录按文件保留哈希和大小。真机、来宾测距、浏览器 WASM 固件和完整设备矩阵未运行。
