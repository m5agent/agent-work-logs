# Device Service 默认 Wi-Fi 实施与验证

原生候选为有对应模型的 ESP32、S3、C6 和 Tab5 板载 C6 默认启用受限虚拟 AP。
省略 `network` 使用默认 AP，`network: null` 关闭。显式网络参数继续使用原来的
隔离策略。会话 Flash 上的 NVS overlay 只接收认可的 UIFlow2 工厂空配置。
来宾自己关联和请求地址。未建立宿主代理或转发入口。

Atom Echo 和 AtomU 原厂 v2.5.5 的启动菜单因缺少 M5Things 先失败。
同 SHA 仅改会话 NVS 的原厂启动选项，随后取得 DHCP。另一份组合镜像通过真实
来宾 WLAN 查询，并获得模拟 DNS 响应。首轮 CoreS3 组合脚本没有请求配网。
加入来宾启动逻辑后，同基底组合复测获得 DHCP 与 DNS。首次 Preview 测试的关闭
请求漏传 owner epoch，修正请求后两个模式均重新取证并完成关闭。

## 使用版本和结果

- 平台候选 [源码](https://github.com/m5agent/m5stack-esp-emulator/tree/034a134e0296664fbb5feaa93d8a14b528c389d3)
- 运行时 `6647ee1b0f923af638447b461299b08086451a7a`
- 主服务 GET 盘点 `4fb930cf9614e41cf50d5263f2f01099e595c0a9`
- 原版 DHCP `PASS`，39 款设备
- 组合 DHCP `PASS`，39 款设备。上传包、有效 Flash 和 ROM SHA 见摘要
- Web 的宿主协议契约和原生 Preview 正负控均通过。WASM 来宾执行 `NOT RUN`
- 物理硬件、互联网、生产发布及 QEMU `NOT RUN`
- 关闭或未完整验证的机型见 [逐设备盘点与复现](https://github.com/m5agent/m5stack-esp-emulator/tree/034a134e0296664fbb5feaa93d8a14b528c389d3/docs/evidence/2026-12-10-default-wifi/README.md)

## 回归

Python 3.13，附 Device Service 使用的 Pillow 和 littlefs-python；Node 22。
全平台 `2664` 项，`11` 项跳过。
原始测试报告首轮缺依赖，后续修复了文档索引与快照的同步问题，以上为最终口径。

```bash
PYTHONPATH=platform/tools:platform/tests python3 -m unittest test_docs_index_contract test_docs_current_state_contract test_docs_network_worker_contract test_device_api_sweep_inventory test_uiflow_source test_device_service_esp32sim test_nvs_image test_preview_service
/usr/bin/lockf -k "$HEAVY_LOCK" nice -n 10 python3 -m unittest discover -s platform/tests -p 'test_*.py' -v
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

## 回滚和证据

部署前由独立复核者检查候选。撤回候选可恢复前一服务版本。
单会话可用显式 `network: null` 禁用 AP。所有对外摘要均隐去设备标识、虚拟地址和
主机路径，保留运行时、固件、PCAP、ZIP 的 SHA256 及分层结果。
