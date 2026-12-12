# PR #478 手机首屏恢复与后备提示

候选 ad50d3d0fe16b5ab7a785c06f9db4f4759696005，主线 27563559610d224a5f2fbedf0919acbf4389f48d。[PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478) · [独立复核](https://github.com/m5agent/agent-work-logs/blob/d9565ef71c2e3be98d2c3fb6ad8a31743c2f1294/records/m5stack-esp-emulator/2026-12-12-device-picker-unit-panel/followups/2026-12-12-pr478-final-independent-review/report.md)

## 390 × 844 实测

独立复核在 c35741c7e5f64ce9baefcdea211afdf273764d70 测得错误详情 y=861.7–931.9，重试按钮底部 y=853.7。候选在选择器与画布之间放置移动端提示。滚到「开始运行」时，提示固定在视口顶部。原生恢复时提供「重试停止」。服务在创建前退出时，显示「已改用浏览器运行」并提供本地「停止」。详情仍保留在画布下方。

- 待恢复的首屏提示 y=326.8–372.8，重试按钮 y=327.8–371.8。按启动键后的提示 y=8–54，按钮 y=9–53。解除恢复请求的受控故障，点击重试清除了服务签发的待确认记录，当时的浏览器来宾仍在运行。
- SIGKILL 只作用于测试启动的隔离服务子进程，当时活动租约为零。按启动键后的后备提示 y=8–54，操作按钮 y=9–53。回到页面顶部，提示 y=326.8–372.8，按钮 y=327.8–371.8。浏览器生成 240 × 240 固件帧，原生创建请求为零，停止后 Worker 从 1 到 0。
- 没有提示时，手机折叠选择器下的画布 y=405.5。五条最近记录切到「其他」，页面 scrollY=0，结果列表从 172 到 0。1440 × 900 显示全部 19 个筛选和 8 张完整卡片，移动提示隐藏。

## Virtual-device validation

Chain Captain 用 UIFlow2 v2.5.5 默认参考固件在 Auto 下创建一次原生会话。240 × 240 屏幕显示 Wi-Fi Connected 和 Service Online。相同会话观测到 1 次 DHCP ACK 和 2 次 DNS 应答。证据在停止前归档，停止后活动租约及可写 Flash 均释放。浏览器与原生运行时的来源和工件哈希见证据摘要。

## 验证

- 用 Node 22.23.5 执行 node platform/tests/test_public_mobile_run_notice.mjs，提供隔离站点、固件文件、证据目录和测试服务端口，验证待恢复状态、浏览器启动和 SIGKILL 后备。npm run --prefix platform/tests test:contracts 也通过。
- Python 3.12.14 运行受影响模块 test_public_site、test_device_service、test_device_service_esp32sim、test_device_service_identity 和 test_camera_dvp_order_patch，共 316 项通过。全量执行 2711 项，跳过 11 项，其余通过。
- 四项生成校验器、git diff --check 和 check_pr_scope.py --base origin/main --head HEAD 通过。

NOT RUN 实体硬件、全设备外设矩阵及回收已经分配的遗留原生来宾。恢复场景使用服务签发的未分配记录和可控的恢复请求错误。原始截图和 ZIP 保留在本地。
