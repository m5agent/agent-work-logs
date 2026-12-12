# PR #478 变基后复测

候选 c35741c7e5f64ce9baefcdea211afdf273764d70，主线 27563559610d224a5f2fbedf0919acbf4389f48d，原 head 6673beba5fdd83d7a53880c90b8387a2589e3896。[PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)

## 冲突与交互

合并后的 Unit 目录加载先核对设备选择与服务连接身份。服务不可达时清除该连接并重新选择可用运行路径。仍可达的服务返回目录业务错误时，在 Unit 面板保留错误。用 project_snapshot.py 重新生成快照。

首次显示未确认的原生会话错误曾令手机画布下移到 y=469.6。将原生恢复和浏览器后备运行提示放到画布下方后，390 × 844 的 Core2 折叠选择器在提示出现前后都保持 y=405.5。连接恢复待处理时切换设备，显式原生启动保持禁用，零会话创建 POST。受控的目录业务错误以及目录连接拒绝均进入各自分支。

1440 × 900 首屏完整显示 19 个系列筛选和 8 张卡片。从键盘激活的筛选按一次 Tab 到首个结果。从 390 × 844 的五条最近记录切到「其他」，页面 scrollY 保持 0，结果列表从 172 回到 0，首张卡片完整可见。

## Virtual-device validation

- CoreS3 UIFlow2 v2.5.5 的 Ultrasonic-I2C 只显示一次「会话已挂载」（PORT.A）。运行时接线编辑器收起，距离不可读的回传显示相应文案。停止后移除草稿，服务活动租约为零。
- 从选择器切换到 Chain Captain 时，真实服务以 HTTP 200 返回空 Unit 目录，显示正常空态。从 Auto 和默认参考固件启动一次原生会话，240 × 240 画面显示 Wi-Fi Connected 和 Service Online。控制器观测到 1 次 DHCP ACK、2 次 DNS 应答和 1 次 NTP 应答。
- 在无活动租约的隔离服务上发送 SIGKILL。相同参考固件在 Auto 下显示后备提示，产生 240 × 240 浏览器 WASM 帧。没有新原生创建 POST，关闭后 Worker 从 1 个降到 0 个。
- 证据摘要绑定原生及浏览器运行时、固件、帧和 ZIP 哈希。截图和原始 ZIP 保留在本地。

## 验证

- Node 22.23.5 运行 npm run --prefix platform/tests test:contracts 通过。初次默认 Chrome 的音频测试观察未播放；固定 Playwright Chromium 后，同一音频契约和整套契约通过。
- Python 3.12.14 和 Node 22.23.5 环境执行全量 platform unittest，2711 项，跳过 11 项，耗时 254.949 秒。
- RUNTIME_COVERAGE_OK、PERIPHERAL_CATALOG_OK、QEMU_PROFILES_OK、PROJECT_SNAPSHOT_OK。git diff --check 与 check_pr_scope.py --base origin/main --head HEAD 通过。
- NOT RUN 真机、全设备外设矩阵、来宾超声波测距精度。测试覆盖工作台、原生会话与指定浏览器后备路径。
