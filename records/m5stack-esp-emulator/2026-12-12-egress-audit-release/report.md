# 虚拟设备验收

平台为 `bb26b32c4ea99d6a4ff7202f31fdbad49b491d59`，esp32sim 为 `ad62dde199648800aa0d767a124421e9a4401d35`。使用平台锁定的服务补丁构建原生运行时，普通二进制 SHA-256 为 `e042ad4eda10a0ade042a3c0992fd8022839547e750f9965f38896c4dcc3b449`。[平台源码](https://github.com/m5agent/m5stack-esp-emulator/tree/bb26b32c4ea99d6a4ff7202f31fdbad49b491d59) · [运行时源码](https://github.com/m5agent/esp32sim/tree/ad62dde199648800aa0d767a124421e9a4401d35)

在独立的 Device Service 中，通过工作台 Auto 选择 Chain Captain 官方 UIFlow2 v2.5.5 并启动。检查 Wi-Fi 控制器的关联、DHCP ACK 和 DNS 回答，再读取帧缓冲、会话事件，并在停止前下载包含 manifest、serial、network 和 frames 的证据包。正常策略收到 1 个 DHCP ACK 和 2 个 DNS 回答。240×240 画面显示 Service Online 和六位 Access Code。MQTT 端口 1883 的决策为 `allowed / allowlisted_tuple`。在另一独立服务设置 `M5_ESP32SIM_UIFLOW_CLOUD=0` 后重复相同输入，决策为 `denied / restricted_network`。两次均逐条核对事件与 ZIP 的 `network/tcp-egress.json`。

NanoC6 使用仓库的 `tests/firmware/c6_coex/run_service.py` 和 R1 固件，序号 1–4 均收到 ICMP 回复，抓包佐证通过。CoreS3 使用本地官方镜像并在启动时挂载 Port A 的 Ultrasonic I2C，串口输出 ESP32-S3 ROM 启动标记，320×240 帧包含 13 种颜色。桌面在 1440×900 下选择后收起，重新展开为四列弹窗；390×844 下选择后收起，页面无横向溢出。两台候选服务停止会话后均为零活动会话和零租约。

第一轮布局脚本读取未选设备时的空画布宽度而失败。复测直接检查已选设备的画布、摘要、弹窗和手机布局。首次原生构建缺少 Cargo 搜索路径，补齐后重新构建成功。公共站点构建器使用独立的浏览器固定版本；常驻浏览器包按本次运行时锁构建，同时验证九个前端依赖文件的摘要。

真机、浏览器 WASM 固件执行、实际账号绑定和全量设备回归为 NOT RUN。本次使用原生来宾和真实工作台，外部服务访问只验证到上述固件画面和网络事件。
