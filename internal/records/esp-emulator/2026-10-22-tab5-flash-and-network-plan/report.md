# Tab5 虚拟烧录能力与网络模拟方案报告

## 背景

用户需要确认两件事：

1. 模拟器能否提供 WiFi 网络，让模拟设备在固件审查时执行联网功能；
2. Tab5 的外设完整闭环虽暂缓，是否仍至少可以烧录固件和启动 UIFlow2。

## 结论

### Tab5

Tab5 当前是可用的部分虚拟主机。2026-10-22 的定向探针重新生成 Tab5 UI
测试镜像，通过真实 `esptool` 以 1 MiB 分块写入 16 MiB 虚拟 Flash：

- 六个非空区段均完成写入；
- 每段均输出 `Hash of data verified`；
- 写后虚拟 Flash SHA-256 与输入镜像一致；
- 从同一份虚拟 Flash 启动，ROM、UIFlow2、C6 ESP-Hosted 均进入运行；
- P4 串口到达 `TAB5_UI_DRAWN 1280 720`。

因此 Tab5 当前至少支持：

- 仿真镜像的虚拟烧录和启动；
- 1280×720 framebuffer 输出；
- 测试触摸路径；
- SIT3088 RS-485；
- C6 ESP-Hosted SDIO 协处理器启动；
- 静态 I2C 寄存器探测。

但它仍不能作为“任意生产 Tab5 镜像无条件烧录”的保证。当前验证依赖与仿真
ELF 匹配的 16 MiB 合并镜像和 8 MiB 以下分区布局，烧录任意生产镜像前必须检查
分区、地址、ROM/eFuse 和镜像长度。

### WiFi 网络

底层能力已经存在：

- `esp-emu` 支持 WiFi SoftAP、WPA2/WPA3、DHCP、DNS、user-mode NAT、
  TAP/vmnet 和 `hostfwd`；
- 内置 WASM 暴露 WiFi 配置以及 Ethernet 帧注入/抽取接口；
- Tab5 的 C6 `network_adapter-v2.12.6` 已经以 ESP-Hosted SDIO 启动。

但当前平台还没有把“虚拟 WiFi 连接 + DHCP + DNS + TCP/UDP”接入统一设备回归。
现有 QEMU 板级 UIFlow2 测试中的 PHY 只是启动 bring-up stub，不是 WiFi MAC/PHY。
所以不能把 UIFlow2 启动成功或 PHY ready 当成联网成功。

推荐先建立独立 network lane：

```text
同一合并固件
  ├─ QEMU 板级通道：显示、触摸、I2C、I2S、摄像头、USB
  └─ esp-emu 网络通道：WiFi、DHCP、DNS、TCP/UDP、抓包
```

第一阶段应选一台 S3 或 C6，让 UIFlow2 代码输出
`WIFI_CONNECTED`、`DHCP_OK`、`DNS_OK`、`TCP_OK`。之后再覆盖 WPA2/WPA3、
错误密码、重连、hostfwd、多设备和 TAP/vmnet。

## 变更范围

- 更新 `README.md`，明确 Tab5 仍可烧录以及网络测试的边界；
- 新增 `docs/tab5-deferred-backlog.md`，记录当前可用能力和暂缓项；
- 新增 `docs/network-simulation-plan.md`，记录网络测试架构、验收矩阵和工期；
- 更新 `devices/esp32-p4/tab5/README.md` 与 `AGENTS.md`，避免把 `partial`
  写成完全不可用。

源码提交：`aa53d4647b07b06ee5025f1228a16ee216a5b819`。

网络设备覆盖边界：

- S3/C6/P4：已有 `esp-emu` 网络后端，可优先接入；
- Core2 ESP32 LX6：不在当前 `esp-emu` 原生目标列表中，需要单独的 WiFi/PHY
  路径或其他运行时；
- CardputerZero：已有独立 Linux 以太网路径，不属于 WiFi。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 平台 Python 测试 49/49 |
| flash | PASS | P4 `esptool write-flash`，六段均 `Hash of data verified` |
| transport | PASS | 虚拟 Flash SHA-256 与输入镜像一致；C6 ESP-Hosted SDIO 启动 |
| device_response | PASS | P4 ROM 与 UIFlow2 进入应用；UI 标记 `TAB5_UI_DRAWN 1280 720` |
| data_behavior | NOT RUN | WiFi、动态 I2C、音频、摄像头、USB、SDIO 未执行 |
| visual_or_physical | PARTIAL | 只确认 framebuffer/UI 标记；未做本轮截图和触摸重绘 |
| 真机 | NOT RUN | 无真实 Tab5 连接 |

## 验证边界

- 本轮没有重跑完整 67-case 外设矩阵；
- 初次使用旧预构建镜像时未命中 UI 标记，该次不作为结果；随后从当前 UI 测试
  文件重新生成镜像并通过；
- 没有验证任意生产 Tab5 镜像可直接烧录；
- 没有验证 UIFlow2 实际连接虚拟 SSID、获取 DHCP 或访问网络；
- 没有验证真实 WiFi/BLE 射频、LAN 发现、功耗、温度或真机行为。

## 风险与回滚

- 对不可信固件联网测试必须放入隔离 VM/network namespace，禁止访问工作站 LAN、
  凭据和云元数据；
- 观察到网络流量不能单独证明固件安全；
- 文档变更可通过撤销源码提交 `d8c19ec` 回滚，不影响已有烧录镜像。
