# 原生 UIFlow2 云端出站验证

默认 Wi-Fi 的前序验证已经覆盖 DHCP、模拟 DNS 和本地 SNTP。旧数据面
只支持无宿主出站的 `restricted` 和显式 `trusted-host` NAT。新模式使用
固件中已编译的端点，按会话把可信解析器返回的公网 IPv4 与协议和端口
一起固定。原生数据面同时校验这组元组，处理本地 DNS/SNTP，并限制
TCP/UDP 流槽。DNS 拒绝特殊用途地址和非网关路由。设备使用临时会话身份，
服务避免自动捕获明文应用流量。允许端点可在出站连接上双向传输，宿主
路由与解析器是信任边界。无宿主转发监听器。

## 端点与证据

- 两份镜像均编入 `uiflow2.m5stack.com:1883/TCP` 明文 MQTT。CoreS3
  还编入该域名的 `80/TCP` WebREPL。SNTP 保留模拟，来宾无需访问公网 NTP。
- 两款设备经原生实时编程串口，分别拿到公网 A 记录、`CLOUD_ALLOWED_MQTT TCP_CONNECTED`
  和 `CLOUD_MQTT_REPLY 20020005`。后者是匿名连接的未授权回复。
- CoreS3 的 TCP 80 探针成功，NanoC6 同端口返回 `ECONNRESET`。
  两款板的其他公网 IP、TCP 443、虚拟网关、宿主 LAN、loopback 与
  metadata 探针均返回 `ECONNRESET`。独立宿主 LAN 负控监听器没有收到
  来宾连接。CoreS3 退出会话返回 `DISABLED` 与 `CLOUD_WIFI False`。
- 首轮 CoreS3 组合镜像未产出可采集的串口探针标记。切换实时编程后，首次
  脚本在 REPL START 后过早读取串口。保留两轮失败记录，复测改为等到
  同一会话的探针结束标记，再导出 evidence ZIP 并停止会话。

[脱敏结果与镜像、运行时和证据哈希](evidence/summary.json)。

## 可重建检查

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
cargo test --locked -p esp-soc --lib allowlist
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
cargo test --locked --release --workspace -- --include-ignored --skip external_
```

平台全量 `2667` 项运行，`2656 PASS`、`11 skipped`。首轮审计清单未同步
OpenAPI 摘要，修复前核对 HTTP method/path 集一致，再更新版本与摘要。
定向平台测试 `46/46`、文档契约 `51/51`、四个生成或目录检查均通过。
运行时白名单单元 `3/3`，原生与 WASM Clippy 通过。
Rust release workspace 共 `2309 PASS`、`37 filtered`，无失败。
`ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops`
补充验证 `47 PASS`。

`network: null` 关闭网络。显式 `restricted` 使用仅本地 AP。运维可用
`M5_ESP32SIM_UIFLOW_CLOUD=0` 保留仅本地默认值。
完整配对、远程运行、WebREPL 交互、其他设备和物理属性留待相应测试。

[平台代码与验证稿](https://github.com/m5agent/m5stack-esp-emulator/tree/1141a1aff2b6b862e56f8d11959dc12114f5a1f5/docs/evidence/2026-12-10-native-uiflow-cloud) · [运行时源码](https://github.com/m5agent/esp32sim/commit/5ef1a27b7caf532aafc70fed677ab5c2e88937d6)。
