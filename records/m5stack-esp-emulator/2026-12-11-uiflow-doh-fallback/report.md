# UIFlow2 云端 DoH 回退验证

旧实现为每个名称只发起一次 HTTPS 查询，解析器卡住会占用整段五秒期限。服务现在按配置顺序尝试多个解析器，为剩余候选分配剩余时间。停止条件是完整答案通过 CNAME、公共 IPv4 和网关路由检查。会话和证据 ZIP 记录命中的一基序号。

## 可复现步骤

1. 从平台固定源码 [CoreS3 固件目录](https://github.com/m5agent/m5stack-esp-emulator/blob/b389de28bfd143d421a01e081a4f787a4fd2322b/devices/esp32-s3/cores3/firmware.json) 下载官方 UIFlow2 v2.5.5 并校验 SHA-256 `60441fe0dc16ab08865ad3cb4f83bd246a6efae61536103bd915109786bd3833`。按 [部署说明](https://github.com/m5agent/m5stack-esp-emulator/blob/b389de28bfd143d421a01e081a4f787a4fd2322b/docs/deployment.md) 提供锁定的原生运行时。
2. 在独立 Device Service 上绑定一个 TCP 测试端点。端点接收 ClientHello 后保持静默，直至客户端主动关闭。将它作为 `M5_ESP32SIM_UIFLOW_DNS_HTTPS` 的首个 HTTPS URL，第二项使用 `https://cloudflare-dns.com/dns-query`。全失败对照把静默端点列两次。
3. 经 `POST /api/v1/artifacts` 上传固件，然后经 `POST /api/v1/firmware/import` 注册 `device_id=cores3` 的 FirmwareManifest。创建会话时指定 `program_mode=uiflow-live`、`base_firmware_id` 和 `expected_base_sha256`，省略 `network`。待会话运行后，用 `POST /api/v1/sessions/{id}/program` 传入 [探针源码](code/mqtt_probe.py) 与 `expected_execution_id=null`。
4. 同一会话读取 `network`、`serial`、`frame.png` 和证据 ZIP。停止使用 `DELETE /api/v1/sessions/{id}?purge=0`，再次读取确认历史为 `stopped`。

## 虚拟设备结果

| 解析器输入 | 云端授权 | 来宾串口 |
| --- | --- | --- |
| 静默 TLS、Cloudflare | `granted`，命中第 2 项 | `DOH_WIFI True`、`DOH_DNS_A 1`、`DOH_MQTT_REPLY 20020005` |
| 两项静默 TLS | `denied/dns_unavailable`，授权为空 | `DOH_WIFI True`、`DOH_DNS_ERROR -202` |

两例均使用 `m5stack-cores3`、运行时提交 `7dfcf70e49b823fc0df33ba2ea5f3861b94b54bf`、二进制 SHA-256 `5c3d56f00fbde26c839a71464c3677d187e1b8bb610809a4085f8dac7081008e`。两例实际运行镜像 SHA-256 为 `e6dbb1cf5c027462c83398c3f69ceabf71c73a1708c629c1eac50e849c3b1a2c`。原始 ZIP 和帧只保留于本地。公开摘要保留哈希与协议状态。[证据摘要](evidence/virtual-device-summary.json)

`0x05` CONNACK 是服务器对匿名 CONNECT 的拒绝，证明来宾与真实 broker 完成协议往返。账号认证、配对、其他板型、浏览器来宾与物理硬件为 `NOT RUN`。

首轮正负对照使用普通 merged 注册接口，创建实时编程会话时均返回 HTTP 409 `uiflow_base_not_admitted`。该轮来宾启动为 `NOT RUN`。复测改用 FirmwareManifest 导入，使用同一官方 BIN。采集脚本首次检查 ZIP 错读顶层字段并退出。随后用原始 ZIP 的 `manifest.session.cloud_egress` 与会话 API、运行时、串口、帧及停机记录逐项核对，两例均通过。

## 回归

初轮全量执行 2687 项，API 清单的 OpenAPI 字节摘要断言失败。核对操作清单后同步摘要，专项契约和修正后的全量套件均通过。

- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 执行 2687 项，含 11 跳过
- `npm run --prefix platform/tests test:contracts` 通过 38 项，Node 22.23.5
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check` 通过
- `git diff --check` 和 `check_pr_scope.py --base origin/main --head HEAD` 通过

可通过将解析器覆盖值设为单个 HTTPS URL 恢复单项查询。部署版本回退则恢复此前平台源代码。
