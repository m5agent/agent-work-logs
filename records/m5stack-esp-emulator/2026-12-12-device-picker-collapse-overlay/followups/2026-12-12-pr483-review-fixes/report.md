# 复现与验证

原复核在基线 `d65d087f50881f436a5620176b959b75c07a4f1a` 观察到后台错误遮挡、搜索框第一次 Esc 清空内容及串口误触发快捷键。候选把停止失败反馈留在弹窗，统一在停止确认后才应用切换。搜索框的 Esc 由对话框捕获，关闭时按需滚动至更换按钮。

1. 在独立状态目录启动候选 Device Service。保留预先验证的浏览器运行时资源，用候选提交替换三个工作台文件，重新生成对应字节数和 SHA-256。用 manifest 校验后提供同源工作台。
2. 使用「连接仿真服务」运行方式启动 CoreS3 UIFlow2 2.5.5。捕获相同会话的 ROM 启动串口、屏幕 PNG 和 evidence ZIP。
3. 打开弹窗并选择 Chain Captain。浏览器只拦截当前 CoreS3 会话的停止请求并返回 503。检查弹窗的可访问告警、当前选中型号、相同会话标识、运行状态及活动租约。
4. 恢复正常请求并点击「重试」。检查旧会话终态为 stopped、活动租约降为零，随后 Chain Captain 成为当前选择。输入搜索词后按 Esc 检查一键关闭。在串口日志聚焦时按 /，检查弹窗、焦点和滚动位置。
5. 启动 Chain Captain Auto 的参考固件。读取同一会话的 `/machine/soc/wifi` 控制器属性并识别实际屏幕上的 `Service Online`。获取 evidence ZIP 后正常切回 CoreS3，旧会话停止，活动租约归零。

## 测试

使用 Node 22.23.5 和 Python 3.12.14。

```sh
npm run --prefix platform/tests test:contracts
node platform/tests/test_public_workbench_browser.mjs
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p test_public_site.py
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p test_serve_api.py
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

工作台 34 项通过，模型浏览器覆盖 5 个视觉模型及 45 条运行型号目录。两个受影响模块分别为 20 项和 26 项。全量 Python 共 2711 项，跳过 11 项。原浏览器执行使用系统 Chrome 时 PWM 波形断言失败，指定 Chromium for Testing 后共享 Node 套件通过。宿主执行结果与来宾验证分别保存。

首轮驱动脚本对 CoreS3 使用 Auto，页面选择浏览器运行，脚本等待原生租约超时。复跑为 CoreS3 显式选择服务，Chain Captain 继续使用 Auto。

截图、会话标识和原始证据包留在本地。公开摘要保留运行时和固件哈希、帧哈希、协议计数、状态和截图哈希。实机、浏览器 WASM 来宾及全设备运行矩阵为 NOT RUN。回滚可撤销修正提交 `587cc0a3fadc135c7fa9b7e649b66f4420f3be46`。
