# PR #478 Chain Captain UART 配件输入卡

源提交 3d58f9e4303981fe64182018ee78941673dde017，上一版 ad50d3d0fe16b5ab7a785c06f9db4f4759696005，主线 27563559610d224a5f2fbedf0919acbf4389f48d。[PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)

## 改动

裸控件来自工作台 index.html 的 Chain 专用表单，以及 public.js 的 renderChainFields。UART 卡片复用 Unit 端口样式，数字项复用工作台控件样式。计数、增量和按键各自放在独立的标签与输入单元中。面板说明配件读回不可用，并在未启动时显示发送条件。原有数值草稿、字段边界和提交接口保持原样。

## Virtual-device validation

- Chromium 390 × 844 的三个数字框宽约 93.3 px，1440 × 900 各 70 px。两种视口中三项同排、标签在上，数字框和配件下拉框高 44 px，卡片无横向溢出。未运行时显示发送条件，运行后可提交。
- 在原生 Chain Captain 上从页面提交 Encoder count=192、delta=192、button=0。默认 0.02 秒 settle 字段保留，原有输入接口返回 HTTP 200，页面报告已发送 UART 配件输入。该步骤验证输入通路，未读取来宾应用对配件数值的呈现。
- 原生 CoreS3 在 PORT.A 挂载 Ultrasonic-I2C。后端报告状态不可读，面板只有一条「会话已挂载」，并显示「当前会话无法读取目标距离」。同会话观察到 ESP32-S3 ROM 串口标记。两个原生会话均先保留证据再停止，释放租约和可写 Flash。
- 390 × 844 无提示时画布 y=405.5。待恢复的提示和重试操作在首屏分别为 y=326.8–372.8 和 y=327.8–371.8；按下启动后固定在 y=8–54 和 y=9–53。SIGKILL 后备契约也继续通过，浏览器 Worker 停止后为零。

## 检查

Node 22.23.5 的 test:contracts 和隔离站点 test_public_mobile_run_notice.mjs 通过。Python 3.12.14 的相关模块共 316 项通过。全量执行 2711 项，跳过 11 项，其余通过。四项校验器、git diff --check 和 check_pr_scope.py --base origin/main --head HEAD 通过。截图和证据 ZIP 保留在本地，摘要附哈希。

NOT RUN 真机、全设备矩阵、实际测距及其他 Chain 配件的来宾行为。本轮覆盖两块板的工作台与指定运行路径。
