# UIFlow2 云出站独立执行报告

## 候选及来源

平台 `f869f3db65a87b6c4c00ac0462a6c7beb01b9ce0`，fork `d740b492428d3ed0ba857c3232864067410bb48f`。用平台锁文件、仓内 service overlay 和已校验 ROM
独立构建 macOS arm64 原生运行时，二进制 SHA-256 为 `e87ff8440cec447fb7dbe527106d037a3373d7ac31f3babd4ac4ac4990aa2131`。
CoreS3 与 NanoC6 官方 v2.5.5 下载件分别匹配登记表的官方和擦除补齐身份。
登记表其余来源作路径核查，未逐一重新下载。

## 独立虚拟设备执行

按目录清单获取官方固件，用隔离 Device Service `/artifacts` 与 `/firmware/import`
导入并确认内容哈希。实时会话使用官方基底和默认网络，串口程序通过原生 Wi-Fi、DNS
和 TCP 发出单次匿名 MQTT CONNECT。组装入口使用独立的探针镜像。非 UIFlow 对照为
NanoC6 Arduino 文档示例。另一隔离服务指向受信任的测试 TLS 解析器，观测慢响应时的
会话创建、来宾网络状态和授权数。

| 场景 | 会话固件 SHA-256 | 网络状态或原因 | 串口观察 | 结果 |
| --- | --- | --- | --- | --- |
| cores3-default | `e6dbb1cf5c027462c83398c3f69ceabf71c73a1708c629c1eac50e849c3b1a2c` | `CONFIGURED` | `REREVIEW_WIFI True`、`REREVIEW_MQTT 20020005` | `PASS` |
| nanoc6-default | `48071928567eed0d067d5d2cca3c95b652811a332f9d81fe681505099b68f43d` | `CONFIGURED` | `REREVIEW_WIFI True`、`REREVIEW_MQTT 20020005` | `PASS` |
| cores3-altered | `2c0488f7d014ad02a4093d7faf699463833a2acb08456a4df840be171e21b88c` | `unrecognized_image` | 串口见证据摘要 | `PASS` |
| cores3-compose | `b1d4fbc5db8fc0c1c4ec591efcc17fdf79371149a9329dec8ba19e31f5a6c229` | `CONFIGURED` | 串口见证据摘要 | `FAIL` |
| cores3-network-null | `e6dbb1cf5c027462c83398c3f69ceabf71c73a1708c629c1eac50e849c3b1a2c` | `DISABLED` | `REREVIEW_WIFI False` | `PASS` |
| nanoc6-arduino | `e524d5ac1f47e2418eb1a9cb784361dcca404e12953dce163acca1404fa24c9a` | `unrecognized_image` | 串口见证据摘要 | `PASS` |
| cores3-slow-dns | `e6dbb1cf5c027462c83398c3f69ceabf71c73a1708c629c1eac50e849c3b1a2c` | `dns_unavailable` | `REREVIEW_WIFI True`、`REREVIEW_NETWORK_ERROR -202` | `PASS` |
| cores3-compose-retry | `fde4ed110f08bc14c639b5f40d11f4853f6124307caa070d1952d2ed56facd8d` | `CONFIGURED` | `REREVIEW_WIFI True`、`REREVIEW_MQTT 20020005` | `PASS` |
| cores3-operator-off | `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091` | `operator_disabled` | 串口见证据摘要 | `PASS` |

匿名返回 `20020005` 代表 broker 拒绝未授权连接，证明 TCP 和 MQTT 响应。
证据摘要只保留有界的串口标记、ZIP 和固件哈希。首轮采集脚本误判了会话分配状态。
修正状态探针后，首次组装已授权但串口结束标记未观察到。明确绑定 UART0 后的新镜像
取得 broker 回包。慢 TLS stub 收到一次请求，在 5.347 秒观测断开，来宾仍关联本地 AP，
授权为零。完成有效观察的会话先取证再停止，保留会话历史。

## 主机检查

- Python 3.12.14 下运行 `PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'`。2,671 项，11 项跳过。定向测试 91 项通过。
- `npm run --prefix platform/tests test:contracts`，Node 20.20.2，`PASS`。
- 运行 `runtime_coverage.py`、`peripheral_catalog.py`、`qemu_profiles.py`、`project_snapshot.py` 的 `--check`、两仓 `git diff --check` 与平台 `check_pr_scope.py`，均通过。
- Rust 1.100.1。原生及 wasm32 Clippy 均通过。执行
  `cargo test --locked --release --workspace -- --include-ignored --skip external_`，
  `PASS`，2313 通过、0 失败、0 忽略、37 过滤。
- 平台对应 head 的 GitHub checks 四项通过。fork 无远端 checks。

## 边界

这轮覆盖上载准入、默认网络、实际 broker 传输和解析故障，结论属于 virtual-device validation。
运行期 Flash 变化后的授权、完整认证/配对、交互 WebREPL、浏览器来宾、真机、其他板及部署
均为 `NOT RUN`。两仓 PR 仍处于复审，常驻服务维持原发布版本。
