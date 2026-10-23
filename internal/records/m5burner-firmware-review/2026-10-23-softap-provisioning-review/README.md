# oMLX Mate：固件 SoftAP 配网审查与模拟器归因

- 日期：`2026-10-23`
- 结果：`PASS`（SoftAP provisioning scope）／`PARTIAL`（whole-device review）
- 工作类型：`hardware_test`（虚拟设备）
- 源码版本：`dev.bot/firmware-review-service` @ `c27a7aa`
- 设备服务：`m5stack-device-service 1.5.0`

## 结论

oMLX Mate `0.2.1` 的固件 SoftAP 配网已在真实 `runtime=network` virtual guest 上跑通：

- 通过 `firmware_ap_password` 关联固件 AP；
- loopback `hostfwd tcp:18080 -> guest:80` 可访问配网页面；
- `GET /` 返回 200，页面包含 SSID/密码/语言/亮度表单；
- `POST /save` 返回 200“已保存”，串口出现预期 RTCWDT 重启；
- 重启后页面从配网页切换为 Mac 安装页；
- `/api/status` 返回 200，`ip=192.168.4.2`、`fw=0.2.1`、`pages=4`。

这条路径证明 AP 关联、portal、表单提交、重启、NVS 持久化和 STA/DHCP 路径可用。但它仍是独立
`network` guest，不能与 QEMU board session 拼成 whole-device PASS，所以整体为 `SIM_PARTIAL`。

## 关键模拟器证据

1. session 已经 `running` 时，第一次 hostfwd 请求仍可能超时/connection reset；随后重试成功。
   这是启动就绪竞态，不应自动归因给固件。
2. portal GET、表单 POST、重启后页面和状态 API 均通过，但 `GET /network` 仍返回：
   `PARTIAL / console_or_boot_visibility / network_data_plane=NOT RUN`。
   这是 runner 未吸收 hostfwd HTTP 证据的归因缺口。
3. 串口 `RTCWDT_SYS_RST` 与 portal 的“正在重启”响应一致；重启后页面和状态 API 成功，
   因此不能把这个 reset 当成固件启动失败。

## 文件

- `report.md`：执行顺序、证据和模拟器优化建议
- `run.json`：结构化检查项
- `evidence/softap-summary.json`：脱敏的 portal/form/status/runner 摘要

## 未覆盖项

- 物理手机 captive-portal UX、真实 Wi-Fi 和 RF：`NOT RUN`
- 同 guest 板级画面 + AP 配网同时验证：`NOT RUN`
- 恶意软件/木马检测：`NOT RUN`
- 其他固件表单/portal：`NOT RUN`
