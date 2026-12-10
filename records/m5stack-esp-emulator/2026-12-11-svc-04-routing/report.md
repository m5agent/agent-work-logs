# Device Service SVC-04 退役路由收口

2026-12-11，ESP Emulator。候选从平台 main 单独分出，使用锁定的
esp32sim `505246cfd0cc42090f537bedc526004b29769efb`。平台源码提交
`73b05e7eb9f0daf19ec60632295075e2736dd9f5`，交付提交 `e22377894389af0bcbc07857674e75bedd6e7931`。构建环境为 Darwin arm64、
Rust 1.100.1。宿主验证使用 Python 3.12.14 和 Node 22.23.5。

## 变更与验收

Device Service 的会话、Preview、目录、容量和 Unit 准入统一使用 esp32sim。
原生请求沿用各自的控制器和夹具协议。旧运行时名和退役夹具参数在分配租约
之前返回具名 409。历史回执使用原运行时标识。

| 路径 | 结果 |
| --- | --- |
| 原版 CoreS3 UIFlow2 v2.5.5 显式云启动 | 两次默认请求均使用 esp32sim。授权为 `granted`，画面可读非零六位 Access Code。来宾 WebSocket 多次收到 FIN。配对码及端点细节已脱敏。 |
| StickS3 原版配网 | 两次同会话门户 HTTP GET、表单提交及 STA DHCP/ARP 通过。停机后中继释放和零租约。 |
| NanoC6 BLE 和 Wi-Fi | 两轮同会话完成连接、ATT 值 `00`、断开，链路期间继续有 ICMP。 |
| CoreS3 LittleFS | 来宾读取导入文件并写回回执。停机后回读镜像确认来宾修改。 |
| StopWatch | 当前原生请求准入和固定 NVS 选择器由宿主回归验证。运行期引用先前的固定 Demo Plus V0.6-OPT 原生配网证据。该版本未在本轮复跑。 |
| 退役字段 | 独立 HTTP 审计和负控确认字段名、409、零租约及无新增会话。 |

[结构化摘要](evidence/routing-summary.json)记录请求、板型、Flash、ROM、运行时和
证据包摘要。来宾均通过独立 Device Service 获证后以 `purge=0` 停机。
首次文件系统夹具因本地源文件扩展名校验被拦截，未进入 HTTP 或来宾。这一
尝试单独保留。第二次请求在缺少 LittleFS 验证器的宿主返回 503。首次平台环境缺少 CI Python 依赖，且测试仍断言旧路由。下一轮暴露了旧 QMP 测试 mock 未清理导致的顺序依赖，已修复并复跑。

## 复现与宿主验证

按照当前源树的部署指南安装固定 ROM 和运行时。CoreS3 将官方 v2.5.5 原件
放在参考缓存，读取设备能力公布的 SHA，再提交 `uiflow_startup`。
StickS3 使用 v0.2.4 四段固件和 `sticks3-open-softap-provisioning`。
NanoC6 使用 `tests/firmware/c6_coex/run_service.py --mode coex`。
三个请求均省略 `runtime`。在同会话读取串口、帧或协议数据，取证后停止。CoreS3 文件系统夹具的源码和回读步骤见交付源码中的 `docs/evidence/2026-12-11-svc-04-routing/README.md`。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

平台全量回归执行 2692 项，2681 项通过、11 项跳过。Node 22.23.5 合约、44 项交付定向回归、4 个验证器、git diff --check 和 PR 范围检查通过。HTTP 审计 131 项通过，前后活跃会话均为零。

## 边界

真机、浏览器来宾、账号绑定、完整 WebREPL 与常驻部署为 NOT RUN。
仓内 AIFlow helper 的新 Preview 请求使用 esp32sim。旧版独立复审客户端若继续发送显式退役运行时，会收到 `retired_runtime`。
此轮验证了平台端公开能力和拒绝契约。旧客户端版本联调属于上线验收。
