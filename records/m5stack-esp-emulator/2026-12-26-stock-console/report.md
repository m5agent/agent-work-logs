# UIFlow2 原厂串口验证报告

## 现象和修复

工作台把原厂启动和代码编辑器的可用性绑定到不同模式，官方镜像启动后运行按钮和串口输入框会变灰。原生服务现在根据板级线路使用 UART0、USB Serial/JTAG 或 USB OTG CDC，工作台读取会话实际能力。连接 USB 时只枚举和收取数据。用户主动运行代码时才打断前台程序并等待 MicroPython 原始提示符。原厂文件系统启动逻辑、联网策略、配对入口和原有实时编程接口继续保留。M5GO v2.6 用公开验证记录中的 Core-16M 原件及补齐摘要匹配现有云端规则。

Tab5 官方镜像用 P4 的 OTG11 全速控制器。原有高速端口和 UART0 均未返回提示符。补全独立控制器和中断后，来宾可通过 CDC 运行代码。早期测试还发现，USB 处理让出执行时会丢掉同批的取屏和进度请求，引发 503。修正队列后，84 组请求均收到回复。详见[控制器证据](evidence/usb.summary.json)。

## 复核范围与操作

本次为 virtual-device validation。平台基线为 `b5d79c7f698916704e31e2d4d6735fec9430ec20`，验证的本地代码为 `ec3a2252ede545a4be35c2979c0c40387a25f02d`。具体运行时基线、补丁、两个原生可执行文件及 ROM 的 SHA-256 均在逐板摘要中。此记录不声明代码已在上游发布。

1. 用隔离的 Device Service 读取设备列表。按 [最终矩阵](evidence/final.summary.json) 中的设备与镜像 SHA-256 确认原件。保留默认 Wi-Fi 配置。
2. 分别以 `stock_uiflow_sha256` 和官方原件经导入得到的 `firmware_id` 创建独立原生会话。读取 `workbench_console`。CDC 在枚举就绪后打开。
3. 对同一会话的 `/console` 发出 run、write、循环 run、携带当前 execution_id 的 interrupt、恢复 run、等待输入的 run 和带当前 execution_id 的 write。确切输入见矩阵的 sources 字段。按串口偏移检查 42、43、中断、45 和 46。程序结束后应回到 idle。
4. 在停止前检查证据包内的控制器计数、串口、执行摘要与清单，停止时保留历史。重新打开工作台，按[浏览器证据](evidence/browser.summary.json)的顺序核对实际控件。
5. 在本记录目录执行下列检查。验证器重新计算源代码哈希、覆盖范围和摘要间引用。原始 ZIP 仅在受控环境中核验，公开摘要已去掉设备标识、会话身份、内部地址、配对数据和原始帧。

```sh
python3 code/verify_public.py evidence/final.summary.json evidence/initial.summary.json --complete
python3 code/verify_public.py evidence/candidate.summary.json evidence/final.summary.json
```

## 结果和边界

[早期记录](evidence/initial.summary.json)保留了标记解析、镜像补齐、过早枚举、Tab5 无响应以及中断误判。后续两条路径各 40 款通过。每条路径中 39 款有执行前后 DHCP 确认，Tab5 使用独立协处理器，在原厂来宾中另测得 Wi-Fi 已连接。38 款观察到云端连接请求获准。Atom Echo 和 AtomU 的该版固件按原有策略仅联网。CoreS3 显示六位配对码，未执行云账号绑定。

候选安装增加了来宾自行复位后的执行状态检测。[五个代表板型复测](evidence/candidate.summary.json)覆盖四种通道和一次补充 DNS 观察。[NanoC6 复位](evidence/reset.summary.json)后旧执行请求得到 409，新程序返回 48。[大程序](evidence/size.summary.json)仍受来宾内存限制，NanoC6 在 38,578 字节算术压力样例上返回 MemoryError，随后小程序可以继续运行。Core2、CoreS3 完成了同一压力样例。

平台主机检查使用 Python 3.12、Node 22 和仓库运行时锁。初次全量检查暴露了 API 清单和状态文档问题。修复后详细计数见[测试摘要](evidence/checks.summary.json)。未运行独立 WASM、物理设备、绑定及远程推送验证。测试仅覆盖工作台的 MicroPython 源码执行。主动 Ctrl+C 或运行代码可能中断固件前台程序，复位可重新启动。回退时将平台代码和运行时锁一起恢复到基线。
