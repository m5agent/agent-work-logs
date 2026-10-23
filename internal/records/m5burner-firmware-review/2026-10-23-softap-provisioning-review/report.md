# oMLX Mate SoftAP 配网审查报告

## 背景

虚拟设备中心 Device Service 从 `1.4.0` 更新到 `1.5.0`，新增：

- `network.firmware_ap_password`；
- loopback-only `network.hostfwd`；
- 对固件自建 SoftAP portal 的访问能力。

目标是在 oMLX Mate `0.2.1` 上验证用户提到的“接 AP 配网”，并把模拟器自身的不完善单独留证。

## 执行

固件：

- 名称：`oMLX Mate`
- 版本：`0.2.1`
- 设备：`StickS3`
- 源 BIN SHA-256：`c3c6ab9a0e8fd92ec19cc1bd3e6b0d0eaaba9f70d21d0df15166dfe6e4103f25`
- composed flash SHA-256：`d4dc0f2b86489477b5b982611c18d25368672025b748c9dd3ada47747df61851`

路径：

```text
runtime=network
profile=generic-observe
net_mode=user,restrict=yes
firmware_ap_password=<redacted>
hostfwd=tcp:127.0.0.1:18080-:80
```

自动探测顺序：

1. 创建一次性 network session；
2. 等待 session running；
3. 轮询 loopback portal；
4. GET `/`；
5. POST `/save`，字段只记录名称，不记录值；
6. 等待重启并 GET 重启后 `/`；
7. GET `/api/status`；
8. 读取 network evidence、serial、events 和 evidence ZIP；
9. 保留 session 历史，不 purge。

## 结果

| 检查 | 状态 | 证据 |
| --- | --- | --- |
| AP 关联 | PASS | esp-emu 成功启动并承载 firmware AP |
| portal GET | PASS | HTTP 200，2092 bytes，SHA-256 `18123f9d…ec2c` |
| 表单 POST | PASS | HTTP 200，687 bytes，字段 `bright/lang/pass/ssid` |
| 重启 | PASS | portal 响应明确说明重启；串口出现 RTCWDT reset |
| 重启后页面 | PASS | HTTP 200，2349 bytes，页面显示 Mac 安装命令 |
| 状态 API | PASS | HTTP 200，`ip=192.168.4.2`、`fw=0.2.1`、`pages=4` |
| runner 归因 | PARTIAL | runner 只报 `console_or_boot_visibility` |

## 模拟器缺陷归因

### 1. hostfwd 启动竞态

第一次请求可能在 session 已变成 `running` 后超时或 connection reset；重试后成功。

分类：`EMULATOR_OR_TRANSPORT`

建议：

- `/wait` 增加 `hostfwd_ready` / `portal_http_ready` 条件；
- session snapshot 区分 `process_running`、`network_running`、`portal_listening`。

### 2. network runner 未吸收 HTTP portal 证据

即使下列检查全部通过：

```text
portal_http=true
form_submit=true
post_config_page=true
status_api=true
reboot_observed=true
```

最终 `GET /network` 仍是：

```text
status=PARTIAL
category=console_or_boot_visibility
network_data_plane=NOT RUN
```

分类：`EMULATOR`

建议：

- runner evidence 增加 `hostfwd_http_checks`；
- 把 portal POST 后页面和状态 API 纳入 `wifi_dhcp/portal/http` 分层；
- 把 `NO EXPECTED MARKER` 与 `PORTAL_HAS_HTTP_RESPONSE` 分开，不能因为 serial marker
  缺失就把已经发生的数据面标成 `NOT RUN`。

### 3. 预期重启

RTCWDT reset 与 portal 的“设备正在重启并连接 Wi-Fi…”响应一致，重启后安装页和状态 API
成功，因此本用例中是预期生命周期事件，不是固件崩溃。

## 验证边界

- 仅 virtual-device validation；
- 没有物理手机、真实 Wi-Fi、RF 或 captive-portal OS 行为；
- AP lane 与 QEMU board lane 是不同 guest，不能写成同 guest whole-device PASS；
- 没有把 setup script 的 pairing token 写入证据目录。

## 风险与回滚

- 使用隔离测试 SSID/密码，没有接触真实工作区 Wi-Fi；
- session 保留历史，未执行 purge；
- 没有提交 Burner，没有批准/拒绝/下架任何版本。
