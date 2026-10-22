# Burner 生产地址切换报告

## 1. 变更范围

本机固件审查服务当前活动的 Burner 远端：

```text
before: LAN Burner endpoint
after:  https://burner.m5stack.com
```

本地监听地址和设备模拟器地址不变：

- 审查控制面：本机回环；
- esp-emulator：本机回环；
- 仅 Burner 服务基址改为生产 HTTPS。

历史工作记录和已归档审查证据中的旧地址没有改写。

## 2. 配置方式

运行时配置：

```text
~/Library/Application Support/m5agent/firmware-review-service/config.json
```

- `burner_base_url` 改为 `https://burner.m5stack.com`
- 文件权限：`0600`
- token 不写入仓库、不写入日志

## 3. 验证

生产域名：

- HTTPS 可达；
- Agent pending 接口返回 `code=200`；
- 当前待审 4 条。

本地服务：

- LaunchAgent `state=running`；
- `/api/health` 返回 200；
- `/api/pending` 通过生产地址返回 4 条：
  - `Pocket Market · ADV 股票看板 5.23`（CARDPUTER_ADV）
  - `Pocket Market · ADV 股票看板 5.22`（CARDPUTER_ADV）
  - `MotoNav v7.12.3`（STOPWATCH）
  - `TulipCC for Tab5 20261022`（TAB5）

服务配置 `submit_enabled=false`，本次没有提交、批准、拒绝或发布任何固件。

## 4. 代码与文档

仓库：`dev.bot/firmware-review-service`

- `README.md`：补充 Burner 生产远端；
- `service/README.md`：配置示例改为生产地址；
- 当前源码提交：`bd45466`。

## 5. 安全提醒

当前长期 Agent token 仍可用于生产接口，但它曾在历史会话上下文出现过。
建议由 Burner 服务端轮换后，仅通过本地运行配置或 secret manager 注入新 token。
本次没有打印或记录 token 值。
