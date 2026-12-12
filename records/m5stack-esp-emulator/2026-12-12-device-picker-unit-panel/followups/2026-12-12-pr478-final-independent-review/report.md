# PR #478 变基后的独立复核

复核候选 `c35741c7e5f64ce9baefcdea211afdf273764d70`、主线 `27563559610d224a5f2fbedf0919acbf4389f48d` 和变基前提交 `6673beba5fdd83d7a53880c90b8387a2589e3896`。结论为补修后合并。[PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)

## P2 · 阻断合并 · 手机首屏看不到原生会话风险提示

在 390 × 844、scrollY=0、选择器收起时，模拟一次打开真实隔离候选服务时会遇到的恢复传输失败。使用候选服务签发的创建凭据建立待恢复记录，仅拦截 reconcile-create 请求，保留设备目录和候选服务连接。主线警告位于 y=256.0–326.2。候选将警告移到 y=861.7–931.9，完全在首屏之外。“重试停止”位于 y=809.7–853.7，底部被裁切。画布仍从 y=405.5 开始。

切换到 Chain Captain 后，显式原生启动保持禁用。切到 Auto 后浏览器产生实际 240 × 240 帧，候选服务观察到零原生创建 POST、零活动租约。此时“上次原生会话可能仍在运行”也落在 y=861.7–931.9。服务 SIGKILL 的同一提示区域在点击启动当下位于当前视口上方，返回页面顶部后位于首屏下方。两次浏览器运行均确认 Worker 停止。

将未确认会话提示和重试操作放到手机首屏可见的位置，例如画布上缘内的状态条。让后备运行的说明在用户点击启动的位置也可见。保留折叠选择器的画布位置，并为 390 × 844 增加断言，检查实际边界与当前视口的包含关系。[恢复提示调用点](https://github.com/m5agent/m5stack-esp-emulator/blob/c35741c7e5f64ce9baefcdea211afdf273764d70/platform/web/public.js#L2030) · [提示容器](https://github.com/m5agent/m5stack-esp-emulator/blob/c35741c7e5f64ce9baefcdea211afdf273764d70/platform/web/index.html#L150)

## 检查与运行结果

- 对旧基线 `8625f05d` 和新基线运行 `git range-diff`，用 `git merge-tree --write-tree` 重建冲突。两个冲突文件为 public.js 和 project-snapshot.md。过时 Unit 响应受选择与服务双重检查约束。候选浏览器注入业务错误时面板显示错误且连接仍有效，注入传输失败时清除服务连接并改用浏览器能力。project_snapshot.py --check 通过。
- 1440 × 900 显示 19 个筛选和 8 张完整卡片。从激活的筛选按一次 Tab 进入结果。390 × 844 选择后摘要获焦，页面纵向位置为 0，横向溢出为 0。
- virtual-device validation。CoreS3 原生固件 v2.5.5 在 PORT.A 确认 Ultrasonic-I2C（0x57），会话 UI 一次显示“会话已挂载”，接线编辑器收起。观察到 ESP32-S3 ROM 串口标记和 320 × 240 帧。停止后清除接线草稿。
- virtual-device validation。Chain Captain Unit 目录 HTTP 200，零 Unit，UI 显示普通空态。Auto 提交一次原生创建，原生固件 v2.5.5 在 240 × 240 帧显示 Wi-Fi Connected 和 Service Online。来自同一实例的 `/machine/soc/wifi` 确认 DHCP ACK 1、DNS 应答 2、NTP 应答 1。
- 原生运行在停止前获取 ZIP，通过 CRC 检查，停止后活动租约为零且可写 Flash 释放。随后将隔离候选服务 SIGKILL，保持静态导出站点可用。Chain Captain Auto 在浏览器产生 240 × 240 帧，原生创建 POST 为零，Worker 数量从 1 降为 0。
- Node 22.23.5 执行 `npm run --prefix platform/tests test:contracts` 通过。受影响 Python 套件共 316 项，跳过 1 项，结果 OK。执行模块为 test_public_site、test_device_service、test_device_service_esp32sim、test_device_service_identity、test_camera_dvp_order_patch。四项生成验证器、git diff --check 与 check_pr_scope.py 通过。[platform-contracts](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48948091886/job/150548591442) · [network-namespace-policy](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48948091886/job/150548591691)
- 初次本地 Node 运行缺少 Playwright，接入锁定版本后通过。首次 CoreS3 自动化未打开高级设置，未启动会话。首次 Captain 网络轮询使用了仅显示网络配置的接口，超时后从同一会话证据 ZIP 的 QOM 快照确认计数，后续直接查询 QOM 再次复现。首次静态导出使用与 Pages 锁定提交不同的运行时，构建器拒绝后换回锁定来源。候选及基线站点和候选服务已停止。
- NOT RUN 真机、真实遗留原生租约的恢复（复核模拟待恢复记录与传输失败）、超声波测距精度、全设备矩阵及本机全量 Python 套件。CI 已通过全量平台契约。脱敏证据只保留板卡、哈希、计数与元素边界。

[结构化运行记录](run.json) · [坐标与同会话证据](evidence/summary.json)
