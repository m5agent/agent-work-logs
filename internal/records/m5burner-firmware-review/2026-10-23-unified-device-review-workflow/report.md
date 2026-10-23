# 固件审查服务：Device Service 1.4.0 工作流对齐报告

## 背景

- 来源：用户指出虚拟设备中心已更新，要求重新核对文档和 API 后优化固件审查流程。
- 现象：旧服务先跑板级 QEMU，再另起 `runtime=network`；这可能把不同 guest 的证据拼成一个
  PASS，也把“任一输入改变画面”误判为交互功能通过。
- 目标：使用当前真实 API 选择同一 guest 执行路径，并产出一致、可复核、可恢复的中文审查结论。

## 结论

状态：`PASS`（审查控制面与虚拟设备 smoke）／`PARTIAL`（被测固件功能）。

关键判断：

1. Device Service live OpenAPI 为 `1.4.0`，设备目录包含 `qemu-unified`、`qemu-wifi`、
   `device-state`、network evidence 和 evidence ZIP。
2. `qemu-unified` 的统一 profile 会同时等待 bundled UIFlow2/BLE probe，不适合直接运行任意
   社区固件；任意 StickS3 固件有网络声明时，同一 guest 的 `qemu-wifi` 是当前安全通用路径。
3. 主路径只调用一次 `/sessions`，串口、frame、input、QOM/flash、device-state、network 和
   evidence ZIP 都来自同一个 session。
4. `ready=true` 可能早于 session `running`，QOM/QMP 读取必须等 session 进入 running；
   否则会出现暂时性的 QMP socket 未就绪。新增等待后 smoke 无证据错误。
5. A/B 翻页声明必须验证两个按键分别造成 frame 变化。仅一键变化或零变化只能是 `PARTIAL`。
6. 网络 `PARTIAL` 不证明网络失败，只说明没有观察到应用级数据面 PASS。
7. Burner 提交仍关闭；正式提交只允许 `versionId`、`passed`、`conclusion`，本地先写 intent
   并等待人工对账，不能自动重复提交。

## 改动范围

- `service/app.py`
  - live `/api/v1/devices` 能力探测和执行路径选择；
  - 主路径 `qemu-unified` 或 `qemu-wifi`；
  - `device-state`、QOM/flash、network 同 guest 采集；
  - 输入能力、声明和 A/B 断言；
  - `review-report.json`、evidence 文件和 SHA-256；
  - 重试时归档旧 evidence，避免新旧文件混合；
  - artifact/composed firmware 双 SHA 校验；
  - 提交 intent/unknown 处理。
- `service/web/index.html`
  - 分层结论和技术差异展示；
  - 网络/就绪 marker 的输入示例。
- `service/README.md`
  - 更新 1.4.0 路由规则与虚拟设备中心接口建议。
- `skill/firmware-review-agent/SKILL.md`
  - 更新职责边界、执行路径、状态机、错误分类、证据规范和 smoke 判据。

## 执行

- 环境：macOS Apple Silicon；本机审查服务和 Device Service；隔离虚拟设备。
- 检查：

```bash
python3 -m py_compile service/app.py
node --check <dashboard-script>
git diff --check
```

- Smoke：通过审查服务 API 触发 `oMLX Mate 0.2.1`，只做虚拟烧录，`submit_enabled=false`。
- 执行路径：`qemu-wifi` / `uiflow2-sticks3-wifi` / 同一 session。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Python compile、dashboard JS syntax、diff check |
| flash | PASS | source BIN hash/size 匹配；设备中心 artifact 和 composed firmware 校验通过 |
| device_response | PASS | boot/UI 首帧 ready；device-state 可读；events 完整 |
| data_behavior | PARTIAL | A/B 两键被接受但双键翻页未验证；网络数据面 NOT RUN |
| visual_or_physical | PASS（virtual-device） | 135×240 非黑 frame，32400 nonblack pixels，8 colors |
| review | PARTIAL | 内容/静态/启动通过，功能声明仍需人工复核；未提交 Burner |

## 验证边界

- 没有物理硬件烧录、复位、电源、串口、触摸或电气测量。
- 同一 guest 的网络证据为 `PARTIAL`；不能宣称 WiFi/网络功能通过。
- 静态字符串扫描不是 AV/YARA 或动态恶意行为分析。
- `qemu-unified` 的 bundled probe 与任意社区固件之间的解耦仍是设备中心 API 缺口。

## 风险与回滚

- 本轮没有批准、拒绝、下架、删除或提交任何 Burner 版本。
- 回滚代码可回到 `dbeb266` 之前的上一个审查服务提交；运行时证据目录保留在服务数据目录，
  不随代码回滚删除。
- 生产提交开关继续保持关闭；任何 `passed=true` 提交都需单独授权并完成 pending 重查与人工对账。
