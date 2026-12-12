# 实施与验收

桌面工作台原来把展开的设备库放在三列网格第一列。选中后现在呈现约 253.5 px 的顶部摘要，并将原列表移入原生 modal dialog。选择、Esc、外部点击和关闭按钮都收起弹窗。Tab 循环限制在弹窗内，退出恢复到「更换设备」。现有 localStorage 项记录展开偏好。手机沿用原来的 details 控件。

| 视口 | 选择器宽度，展开 → 收起 | CoreS3 Canvas，基线 → 候选 | 固件宽度 | Unit 宽度 |
| --- | --- | --- | --- | --- |
| 1440×900 | 495.4 → 253.5 px | 542.6 → 990.0 px | 304.0 → 368.0 px | 864.6 → 1376.0 px |
| 1280×800 | 437.8 → 253.5 px | 440.3 → 869.7 px | 304.0 → 328.3 px | 762.3 → 1216.0 px |
| 390×844 | 358.0 → 358.0 px | 356.0 → 356.0 px | 358.0 → 358.0 px | 358.0 → 358.0 px |

桌面弹窗宽 768 px，两个桌面尺寸均显示 19 个分组入口（含「全部系列」）、4 列、12 张完整卡。实测搜索、激活 Cardputer 系列后一次 Tab 到第一结果、Esc 恢复焦点、滚动位置稳定。手机收起后 Canvas 起点 y=405.48 px，恢复和 fallback 状态条下缘 y=372.83 px。截图由 Chromium 158.0.8127.108 生成。

## 来宾与服务证据

- CoreS3 使用本地导入的 UIFlow2 镜像，在工作台选设备后挂载 Port A 的 Ultrasonic I²C。创建请求、会话回读和网页「会话已挂载」一致。ESP32-S3 ROM 标记和 320×240 非单色帧均已观测。
- Chain Captain 通过桌面弹窗选择，Auto 使用原生服务，捕获 ESP32-S3 ROM 标记和 240×240 非单色帧。控制器回读报告关联成功、1 次 DHCP ACK、2 次 DNS 应答。
- 两个原生会话均在停止前下载并校验 ZIP。停止后回读终态，活跃会话和 lease 都归零。固件输入及执行 SHA-256、运行时与帧哈希见 [来宾证据](evidence/guest-summary.json)。
- 手机恢复用持久化记录和 503 reconcile 负控，创建和 prepare-create 请求为零。Fallback 仅对创建前的 devices 请求注入 503，Chain Captain 实际进入浏览器 WASM，读到 ROM 标记且停止后关闭 Worker。该候选使用已部署基线的 WASM 资产和校验清单，并覆盖本 PR 的工作台文件。普通无来宾的站点导出也成功。

## 自动检查

- Node 22.23.5，`npm run --prefix platform/tests test:contracts` PASS，共 39 个入口。
- `node platform/tests/test_public_workbench_browser.mjs --device-picker-only` PASS，6 项，使用无 guest 站点导出。
- Python 3.12.14 配合 Node 22，`test_public_site.py` 20 项、`test_serve_api.py` 26 项通过。全套 `PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'` 2711 项，11 项按套件条件跳过。
- `runtime_coverage.py`、`peripheral_catalog.py`、`qemu_profiles.py`、`project_snapshot.py` 均通过 `--check`，`git diff --check` 和 `check_pr_scope.py --base origin/main --head HEAD` 通过。

## 保留的失败与限制

- 第一次 picker 合约发现弹窗的滚动条预留导致画布缩窄。按实际滚动条宽度预留后复跑通过。
- 第一次测试用了系统 Node 和缺依赖的 Python，记录了工具环境错误，CI 对齐环境复跑通过。共享 Node 合约第一次用系统 Chrome 时，独立音频用例未读到 PWM 波形。第二次到达工作台 mock，发现缺少 matchMedia；修复后用 Chromium headless shell 的完整合约通过。
- 全工作台宿主测试在基线及候选均停在 AtomS3 Lite 的旧 Unit 状态文案断言。独立可视模型广测的基线停在旧标签位置断言，候选停在既有能力说明文案断言，源码中的该能力文案相同。
- 首次 fallback 测试从带预选的链式设备链接起步，进入默认浏览器路径，未触及降级，保留为测试前提失败。正确的手机切换选择路径和 503 前置故障复跑通过。
- NOT RUN 为实机测量、全设备矩阵、QEMU stock guest 和 StackChan 专项 runner。此次验收范围为设备选择，以及所列 CoreS3 和 Chain Captain 路径。

回滚可用 `git revert d65d087f50881f436a5620176b959b75c07a4f1a`，设备目录、运行时和服务状态无需迁移。

## 交付前复测

最终分支提交为 `d65d087f50881f436a5620176b959b75c07a4f1a`。首轮原生来宾与手机恢复、降级记录来自候选 `bdd0d45e5d069decafbd52551e9cd92b0bade753`。两次执行的 `platform/web` Git 树相同，标识为 `e20e92396a55f2c24796665c51e7634ef0ed809a`。交付前重新校验了两份原生会话 ZIP 的 SHA-256 与 CRC。

使用两个独立 Device Service 加载基线和候选，在 Chromium 158 中用同一个 CoreS3 模型比较实际 canvas。1440×900 从 542.64 px 增至 990.00 px，1280×800 从 440.25 px 增至 869.69 px。两个桌面视口的摘要均宽 253.47 px。390×844 下基线与候选画布都宽 356 px，顶边都位于 405.48 px。桌面选择前通过未收录的设备链接进入无预选页面。手机从已选择的 CoreS3 展开列表。对话框截图等待可见的设备图片解码。两个测量服务的会话列表为空，已停止。

选择器专用 Playwright 合约覆盖桌面首次用 Enter 选中后焦点移动到「更换设备」、弹窗搜索、双向 Tab 循环、Escape、外部点击、选中关闭、刷新恢复，以及 localStorage 被拒绝时的设备切换。修正两个测试脚本里与现行界面不符的中文断言后，工作台浏览器回归通过 32 项。可视模型回归还曾因 Fire v2.6 没有登记 3D 模型而超时。该设备正常使用通用外壳，测试按模型清单验证可用渲染器。

在同一无固件运行时的站点导出上，`node platform/tests/test_public_host_models_browser.mjs` 检查了 5 个纯可视机型及 45 个设备条目，全部通过。已登记 3D 的机型须取得相应模型，站点未包含运行时的条目须保持启动按钮禁用。
