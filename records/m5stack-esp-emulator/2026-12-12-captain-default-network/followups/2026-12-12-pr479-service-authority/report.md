# PR #479 第五轮复核修复与复验

## 范围

在隔离 Device Service 和 Chromium 中启动 `chain-captain` 的官方 UIFlow2 v2.5.5。旧版 `1f90fe6b003b8cee1dc93677b79484f2ac7c473b` 复现问题，修复版 `f9e106636103fafbd334844c94767b4425ff1aaf` 复验。两边使用相同的 esp32sim `97e7279cff7cd802bd469f2a207a80d252a8adba`，原生可执行文件 SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`。Pages 的 WASM SHA-256 为 `5b87e421da63f2e40c9ad8f050f582b319259edecaf485e389c147fc3fc1be90`。

## 复现与结果

使用 `platform/tools/serve.py` 启动仅在本机监听的测试服务，分别指定独立状态目录和控制凭据文件。静态工作台代理提供两个地址，其 API 路由指向同一个后端。用 `GET /api/v1/sessions` 验证活跃租约数量。测试凭据、请求标识及配对码已删除。

| 项目 | 旧版 | 修复版 |
| --- | --- | --- |
| 地址别名 | Auto 在地址 A 创建原生会话。断开 A 路由后连入同一进程的别名并运行，服务报告两个活跃租约 | 别名返回相同实例身份。Auto 进入浏览器 WASM，渲染 240×240。原生租约数保持一个，恢复记录保留 |
| 首次创建时钟偏移 | 浏览器快一小时，创建端点返回 HTTP 400。校正时间后刷新仍是 `stop_pending` | 浏览器快一小时和慢一小时均成功启动原生会话。创建时限由服务签发 |
| 控制凭据轮换 | 旧凭据 HTTP 401，新凭据 HTTP 200。工作台仍要求旧凭据，服务上的活跃租约已经归零 | 新凭据查询活跃目标收到 `pending` 与空会话 ID。释放后收到 `released` 与空会话 ID。重连后清除记录和提示 |
| 原标签页与副本 | — | 带 opener 的浏览器标签页继承了记录，原标签页持续运行且租约数仍为一。浏览器中的旧版记录在原会话活跃时保持 `stop_pending`。原会话停止后，带 opener 的标签页可重试并清除记录 |
| 同一地址重启至空状态 | — | 新状态目录收到不同实例 ID。用原 ID 查询返回 HTTP 409，切换后的舞台回到 `model`，新原生会话可以启动 |
| HTML 502、SIGSTOP、SIGKILL | — | HTML 502 转为浏览器并显示降级提示。SIGSTOP 后 5.47 s 转为浏览器，随后观察到帧。SIGKILL 后 0.98 s 观察到浏览器帧 |
| 显式浏览器和上限 | — | 显式浏览器运行渲染 240×240。独立标签页请求第二个 Chain Captain 原生租约，收到 HTTP 429 和具体上限提示 |

原生路径的工作台显示固件正在运行。来宾的 `esp32sim-sta` 控制器报告 DHCP ACK 1、DNS 回应 2、NTP 回应 1。该次启动的画面显示 `Wi-Fi Connected`、`Service Online` 和 `UIFlow2 v2.5.5`。原生 Flash SHA-256 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。截图和串口 SHA-256 见[证据摘要](evidence/summary.json)。串口捕捉到启动信息，联网结论以控制器计数和来宾屏幕为准。

普通会话端点的独立权限问题已登记。隔离验证中，轮换后的凭据可以通过普通端点列出、读取并停止旧凭据创建的测试会话，三个请求均返回 HTTP 200。新恢复端点在该会话活跃时只返回无会话标识的状态。[Issue #480](https://github.com/m5agent/m5stack-esp-emulator/issues/480)

## 机制与兼容

服务设备目录通过 `workbench_instance_id` 标识状态目录。创建前，工作台在 `/sessions/prepare-create` 取得服务生成的凭证，再写入浏览器恢复记录，随后提交创建。服务串行化凭证保留、绑定和恢复。新的实例 ID 与当前未知实例的原生启动限制均有合同用例。旧格式仍可恢复。无法关联到旧凭据的旧格式恢复会在可能存在活跃绑定时等待。回滚路径为重新部署上一版本的 API 和静态工作台，旧版工作台无法使用尚存的新格式恢复凭证，服务本身继续管理租约到期。

## 检查与边界

- `python3 -m unittest test_device_service -k workbench` 和 `python3 -m unittest test_serve_api.ServeCreateRecoveryApiTests`：4 项通过。
- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`：`Ran 2706 tests in 244.902s`，`OK (skipped=10)`。执行时使用 Node 22.23.5。
- `npm --prefix platform/tests run test:contracts`：Node 22.23.5，39 个脚本全部退出 0。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check` 和 `project_snapshot.py --check` 均通过。
- `git diff --check` 和 `check_pr_scope.py --base origin/main --head HEAD` 均通过，证据变更共 48,564 字节。
- OpenAPI SHA-256 与审计清单一致，`3701f91ce1745c696465ac33afa883f0edc463dda7b41561fa14942689e3eaac`。

两个故障注入服务和遗留 opener 复核实例均已停止。退出前已释放活跃租约并关闭验证标签页。

NOT RUN 包括物理硬件和射频测量、线上部署或生产服务行为、完整来宾矩阵、托管 Preview 恢复、UIFlow 云端账号绑定和代码下发、本轮重复限速传输 16 MiB（上传实现未改动）。
