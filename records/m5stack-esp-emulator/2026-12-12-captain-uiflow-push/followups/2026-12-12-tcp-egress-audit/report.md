# Chain Captain TCP 出站决策

## 线上归因边界

原先的历史记录只保存了 MQTT 主机的宿主固定解析和来宾 TCP 重置。原版解析器对没有白名单条目的 A 查询会返回本地模拟 DNS 地址。已登记但宿主解析失败的名称返回 NXDOMAIN。虚拟网络以协议、目的 IPv4 和端口检查 TCP SYN，未授权的 IP 字面量也会在 NAT 前收到 RST。固件 URL_RUN 接受云端提供的 HTTPS URL，缺省端口为 443，URL 也可以带显式端口。历史记录无法区分配对主机、其他域名或 IP 字面量。

[原运行时 DNS 与 TCP 规则](https://github.com/m5agent/esp32sim/blob/97e7279cff7cd802bd469f2a207a80d252a8adba/esp-soc/src/net.rs) · [UIFlow2 Chain Captain 程序运行文档](https://docs.m5stack.com/en/uiflow2/chain_captain/program)。

## 同镜像前后对照

官方 Chain Captain 镜像补齐至 16 MiB 的 SHA-256 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。平台基线为 `6cbcd8f7efea9b56552aa5fd9e28a7de9368a2b0`，运行时为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。候选设备测试使用平台 `d4711cd2c24aaa125d9b364ae291d1752c1ae995`。最终平台 `68f4e46cfce36f4fd378ffc291261cb45d6cb358` 仅同步 OpenAPI 文件摘要到 API 验证清单。运行时为 `ee86c2d98a8afb1412ff0c2ca55642b6f4b875d4`，候选二进制 SHA-256 为 `1585ef4f54d7620b9dc889a74c4ffbc2e4ffb3c331bec271a4134bb21918c16b`。

| 虚拟设备场景 | 结果 |
| --- | --- |
| 基线默认策略，MQTT fixture | 串口有 9 次重置，无 TCP 决策事件 |
| 候选默认策略，同一输入 | MQTT 1883 有 1 条允许，三类 HTTPS 目的各有 3 条拒绝。未登记域名和 SNTP 查询共享 DNS 回答，保留两个关联。字面量的 DNS 列表为空。ZIP 和会话事件一致。 |
| 候选原版启动，真实 UIFlow MQTT | 显示六位 Access Code。只保留帧哈希和位数。 |
| 候选临时操作员策略，合成 Run Once | 测试端点 TCP 443 允许。原版固件校验下载的源码，执行后 240×240 帧全部为绿色。 |
| 串口与停止 | 四轮默认串口及独立 USB 每轮各有一次 banner。证据收集后用 `purge=0` 停止，Flash 已释放。 |

## 可复现用法

按项目的运行时锁构建原生 Device Service。在隔离服务上走 `POST /api/v1/artifacts`、`POST /api/v1/firmware` 和 `POST /api/v1/sessions`，请求 `device_id=chain-captain`。默认原生会话会自动使用受限 Wi-Fi，通过 `GET /api/v1/sessions/{id}/events` 读 `tcp_egress` 与 `tcp_egress_summary`，用 `GET /api/v1/sessions/{id}/evidence?include=manifest,network,serial,frames` 获取同一证据 ZIP。

在另一个隔离会话仅把运行时的 MQTT 对端拨号转到本地 fixture，保留来宾 DNS、TCP 策略和 HTTPS 转发路径。fixture 对来宾原版 MQTT CONNECT 和 SUBSCRIBE 返回 CONNACK 与 SUBACK。往来宾 file 订阅 PUBLISH `file_op=8`、`taskId`、`pkg_sn`、`url`、`size`、`sha256`、`run_mode=once`、`expiresAt`。三个负控用于区分同一主机未授权端口、未登记域名和文档 IPv4 字面量。每组使用 HTTPS 默认端口 443。

正控只在试验服务的临时配置精确授权 `httpbingo.org:443`。URL 形为 `https://httpbingo.org/base64/<base64 source>`，消息长度和摘要对源码字节计算。

```python
import M5
M5.Lcd.fillScreen(0x00ff00)
```

新事件记录来宾时间、地址、端口、DNS 关联、决策及原因。允许与拒绝各保留前 32 条，后续计数合并。只记录元数据，不记录响应、URL 路径、消息正文或 Access Code。公开记录仅含脱敏摘要和哈希。

## 兼容性与回滚

真实云端下载的域名和端口属于 NET-09。静态注册表与可执行 Flash 的测量及写入撤销约束保持原样。取证覆盖启用了审计的原生 STA IPv4 会话，权限沿用 `serial.read`。必要时可回退到 #481 的平台及原运行时锁，以停用新增事件和 ZIP 成员。

物理硬件、实际账号绑定与云端下发、浏览器来宾和 P4/C6 sidecar 独立设备实测均为 NOT RUN。

## 自动化验证

在 Node 22.23.5 下，平台全量发现命令的最终输出为 `Ran 2712 tests in 249.506s`，`OK (skipped=11)`。首轮报告一项失败，OpenAPI 描述更新后 API 扫描清单仍固定旧摘要。核对全部路由和方法后更新摘要，清单定向测试和全套复验通过。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm --prefix platform/tests run test:contracts
cargo test --locked --release --workspace -- --include-ignored --skip external_
git diff --check
python3 platform/tools/check_pr_scope.py --base 6cbcd8f7 --head HEAD
```

定向平台测试 76 项通过。Node 合约、四项平台校验器和 PR 范围校验均通过。运行时网络定向测试 15 项通过，工作区全套 2,364 项通过、38 项按 CI 参数过滤。原生和 WASM Clippy 通过。
