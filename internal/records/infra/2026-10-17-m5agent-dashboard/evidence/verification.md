# 验证记录

- 采集时间：2026-10-17 23:5x CST
- 代码版本：`bdae5a1`

## 部署

```text
launchctl print gui/<uid>/com.m5agent.dashboard
  state = running
  pid = 4839
```

监听：`0.0.0.0:8090`

## 健康检查

```text
GET http://<loopback>:8090/api/health -> 200 {"ok":true,...}
GET http://<LAN-IP>:8090/api/health -> 200 {"ok":true,...}
```

## 快照（脱敏见 redacted-snapshot.json）

```text
summary: services_up=5 services_total=7 devices_online=5/5
         devices_busy=0 active_tasks=0 active_agents=1
services: device-center up, agent-center up, wecom-bridge up,
          openviking up, firmware-review not_configured,
          agent-log-collector not_configured, host-broker up
adapter_errors: []
```

## 测试

```text
cd <dashboard-checkout>
./.venv/bin/python -m pytest tests/ -q
8 passed, 1 warning
```

## 截图

- `overview.png`：总览（服务、硬件、工作中的 agent、最近事件）
- `hardware.png`：硬件页（5 台设备、状态、可分配、占用、心跳）
