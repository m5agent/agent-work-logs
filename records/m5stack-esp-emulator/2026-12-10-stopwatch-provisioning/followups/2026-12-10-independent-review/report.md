# StopWatch 原版配网独立复审

## 结论

平台 PR #450 基于 `a78b4ed1f1bf7d33456c01c33f665a47d4f3cb5a` 变基，复审提交为 `b5defab8855b05b85b0c121f5d4ee716e27d05ce`。合并门禁 FAIL，PR 保持开放。现行 esp32sim 的首次配网通过，保存配网配置后的一次显式复位触发来宾任务栈溢出，引起第二次复位。当前运行时提升阻断继续保留。[平台 PR](https://github.com/m5agent/m5stack-esp-emulator/pull/450)

退役 QEMU 组合 `67e78237fe35a1b81b0e2e3070c72b7e415dc4bf22e3506162c78a2c51da609a` 的两次 trace-off PARTIAL 均发生在门户退出后的 STA 阶段。匹配对照和 trace-on 结果保留。历史 QEMU 时序差异的成因仍未确认。[历史证据](https://github.com/m5agent/m5stack-esp-emulator/blob/c37d77832555b2e214352f87e5ce4daca6985144/docs/evidence/2026-11-23-s3-watch-native-wpa2/summary.json)

## 审查与修复

- 阻断定位在保存重启路线。`platform/tools/device_service.py:12780` 向运行时发出一次 reset。两次复验均在复位后的 STA 第一次扫描列出 AP 后，串口记录 `A stack overflow in task sys_evt has been detected.`，随后出现 `RTC_SW_CPU_RST`。来宾第二次启动后完成 DORA/ARP。现有网络回执按最终协议结果给出 PASS，独立验收同时核对了完整串口和来宾复位次数。[复位入口](https://github.com/m5agent/m5stack-esp-emulator/blob/b5defab8855b05b85b0c121f5d4ee716e27d05ce/platform/tools/device_service.py#L12780)
- 复查原作者 `6647ee1b0f923af638447b461299b08086451a7a` 的保存重启原始 UART 归档，包含一次显式复位和随后取得地址，无 `sys_evt` 栈溢出。两个独立失败样本均使用 `8c0f0431`。运行时版本、会话输入时点和本机调度差异尚未做成对隔离，当前只定位到来宾 `sys_evt` 任务栈溢出，触发机制待查。[原实现记录](../../report.md)
- `platform/tools/device_service.py:14887` 的新增集合判断对 JSON 数组和对象抛出 `TypeError`。改为元组匹配后，两种输入沿原解析路径返回 `409 not_supported_on_runtime`。服务入口回归用例先失败后通过，本轮隔离实例的 HTTP 负控也通过。[修复](https://github.com/m5agent/m5stack-esp-emulator/commit/b5defab8855b05b85b0c121f5d4ee716e27d05ce)
- 显式门户 profile 只接入 StopWatch 匹配板型和具备虚拟客户端的固定运行时。既有 `network.softap.provision` ACL、生效范围和固定受限模式都在准入路径上。私有 socketpair 连接 esp32sim 虚拟 AP、虚拟 STA 和协议对端，数据经来宾 Wi-Fi 控制器。错误板型和显式 NAT 均被拒绝。[服务准入](https://github.com/m5agent/m5stack-esp-emulator/blob/b5defab8855b05b85b0c121f5d4ee716e27d05ce/platform/tools/device_service.py#L14878) · [运行时接线](https://github.com/m5agent/m5stack-esp-emulator/blob/b5defab8855b05b85b0c121f5d4ee716e27d05ce/platform/tools/device_service_esp32sim.py#L403)
- #447 的默认 STA 仍为 restricted。#449 审查时的 allowlist 入口要求隐式默认网络及 UIFlow2 的 `esp32sim-sta`，显式 StopWatch 门户处于其它分支。#449 合并组合、外网和 allowlist 的来宾实测为 NOT RUN。[#449 审查对象](https://github.com/m5agent/m5stack-esp-emulator/pull/449)
- 变基重新生成项目快照，并校验 OpenAPI 的 107 个端点和方法及全部路径定义等同于新基线。真实的 schema 差异涉及 `Device` 和 `NetworkExecution`，API 审计清单只更新契约哈希。PR 范围检查记录 22,185 字节新增证据。新增文件按文本内容检查，公开摘要无原始抓包、固件、凭据或唯一设备标识。

## 独立复现

macOS arm64，Python 3.12.14、Node 20.20.2、Rust 1.100.1。用主分支锁文件、service-control overlay 和锁定的 S3 ROM 独立构建 esp32sim，运行时提交 `8c0f0431ec81017cfc0cfaf62835856c13fbe2e9`，二进制 SHA-256 `315a2ce5b25f31b577213d353c27edf6bfeb649cc8908bb3e01f6c9d7dc398ae`。每轮在独立 Device Service 串行创建会话。原版镜像的 SHA-256 及 16 KiB 空 NVS 已逐字节确认。门禁复用原配网流程的六次按键和触摸，独立检查画面、串口和 PCAP。 [原版导航与输入](https://github.com/m5agent/m5stack-esp-emulator/blob/b5defab8855b05b85b0c121f5d4ee716e27d05ce/docs/evidence/2026-12-10-stopwatch-provisioning/summary.json)

- StopWatch Demo Plus 冷启动 5/5 PASS，起跑 1 分钟负载 3.98–4.40。每轮在面板看到 Connected，抓包包含 2 次 DORA 和 4 条双向 TCP payload 流。串口依次出现 `Config exit requested from web`、`Starting station` 和 `WifiStation: Got IP:`。
- StopWatch Demo Plus 保存重启 FAIL。最终 head 起跑负载 3.61，同运行时的初次变基对照负载 4.09。两个样本均发生 `sys_evt` 栈溢出和软件复位，之后的新抓包区间均有第 3 次 DORA 和 STA ARP。复位日志在故障后再次出现 `Starting station` 与 `WifiStation: Got IP:`，无需重新提交门户。
- StopWatch UIFlow2 v2.5.5、CoreS3 UIFlow2 v2.5.3 默认模式各 1/1 PASS。两款均用 `esp32sim-sta/restricted` 取得 1 次完整 DORA，并产生彩色帧。

每轮先取并验证证据 ZIP 的成员哈希，再以 `purge=0` 停止会话，保留最终抓包以核对隔离、DORA、TCP 和清理状态。日志摘要省略地址、设备标识和原始会话标识。精确身份、帧和原始日志摘要的 SHA-256 见[逐轮证据](evidence/review-summary.json)。

首轮本地观察脚本误读了门户回执中的 `mode` 字段。修正后在最终 head 重跑。保存重启的单次串口 HTTP 读取最多 64 KiB，漏过了后续重启与取址。独立复核两个会话的完整 ZIP 内 USB 串口日志与停机抓包后，确认两轮都发生相同的栈溢出和额外复位。旧 head 的首轮全量另有 1 项测试环境失败，测试目录检测到本地安装的运行时，影响预期后端缺席的能力测试。终版全量采用 CI 的缺省资产视图，保留原测试断言。

## 执行命令与边界

```sh
CARGO_BUILD_JOBS=4 python3 scripts/bootstrap-esp32sim-runtime.py --rom-dir "$ROM_DIR"
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
gh pr checks 450
```

来宾回放使用 `POST /api/v1/sessions` 注入同镜像，冷启动和保存重启显式指定 `stopwatch-open-softap-provisioning`，两款 UIFlow2 用例省略网络和运行时选项。仅保存重启用例调用同会话 `POST /reset`，读取第二代 socketpair 对端、新抓包区间和 ZIP 内的完整复位后串口。测试运行器将本地临时侦听端口映射到隔离验证范围。一次缺省资产的 HTTP 单测使用了系统临时端口，随后在规定端口范围复跑。重负载构建、来宾和平台全量串行持有共享锁。

针对性检查 64/64 PASS。完整 Python 套件 2666 项，2655 PASS、11 skipped、0 失败，耗时 249.418 秒。Node 20 契约、四个验证器、diff 和 PR 范围检查均 PASS。GitHub 的 push 和 PR 事件均通过 `platform-contracts` 和 `network-namespace-policy`。 [CI 记录](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48484327637/job/148939351661)

NOT RUN 包括历史 QEMU 复跑、WPA2、#449 合并组合及外网、实体和 RF、浏览器来宾、独立 managed Reviewer 审查、常驻部署。独立复验范围涵盖本次指定的五轮原版配网、保存重启和两款设备的默认 UIFlow2。原作者的预配网、Arduino Display 和 Bargraph 结果保留在原报告。未产生平台合并提交。
