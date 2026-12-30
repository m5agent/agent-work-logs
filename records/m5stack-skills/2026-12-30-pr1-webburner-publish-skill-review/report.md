# m5stack/skills #1 WebBurner 发布 skill 评审报告

## 背景

`m5stack/skills#1` 由组织成员 `Ocean-lhy`（Dylan Luo）提交，新增
`skills/m5stack-webburner-publish/`，包含 SKILL.md、references、示例清单与
`scripts/webburner.py`，并同步更新中英文 README。PR 声称：

- `python3 scripts/validate.py` 通过；
- 本地 `check` 对有效清单通过、对占位 ID 失败；
- `login` 拒绝非交互终端，HTTP 源被拒；
- 未认证 `devices` 对 `https://burner.m5stack.com` 返回 HTTP 403
  `请求签名无效 REQUEST_SIGNATURE_INVALID`；
- 交互式 `login` 与确认后的 `upload` / `update` 尚未在普通开发者账号下验证。

- 仓库：`m5stack/skills`
- PR：<https://github.com/m5stack/skills/pull/1>
- head：`8233b44281e54cfe78c20fb26c1e299ac0ddd48a`
- base：`668e8092b08b049d6aa448823fc13f9d9dce5a30`（`main`）
- 评审时状态：OPEN、MERGEABLE、CLEAN、0 comments、0 reviews；CI `validate` 成功

## 改动范围

`git diff --stat base..head`：11 文件 +430/-0：

| 文件 | 作用 |
| --- | --- |
| `README.md` / `README.zh-CN.md` | 新增一行 skill 索引 |
| `skills/m5stack-webburner-publish/SKILL.md` | 63 行指令，含安全要求与写入确认流程 |
| `skills/m5stack-webburner-publish/LICENSE` | MIT（2026 M5Stack） |
| `skills/m5stack-webburner-publish/TESTING.md` | 内部试用说明与已知限制 |
| `.../references/{api-scope,cli,review-checklist}.md` | 接口范围、CLI 用法、发布自查 |
| `.../assets/firmware.example.json` | 占位符清单示例 |
| `.../scripts/requirements.txt` | `requests>=2.32,<3`、`keyring>=25,<26` |
| `.../scripts/webburner.py` | 246 行 CLI：本地预检、来源校验、凭据库、确认摘要、写入门禁 |

## 执行环境与命令

环境：macOS arm64，系统 Python 3.9.6；临时 venv 安装 `requests 2.32.5`、
`keyring 25.7.0`；上游仓库仅临时克隆，无任何写入。

```bash
python3 scripts/validate.py
python3 scripts/webburner.py check <manifest>
python3 scripts/webburner.py new-version <manifest>
python3 scripts/webburner.py check <manifest> --action update
python3 scripts/webburner.py login </dev/null
WEBBURNER_ORIGIN=... python3 scripts/webburner.py devices
curl -sS -H "Accept: application/json" https://burner.m5stack.com/api/v1/devices
python3 test_confirm_flow.py   # mock request/vault 的 host-level harness
```

## 结果

### 规范与 CI

`validate.py` 输出 `OK: 6 skills`，退出码 0。skill 名称与目录一致，description 为
450 字符英文，正文 63 行，LICENSE 存在，中英文 README 同步更新，skill 内相对链接均有效。
head 的 CI 两个 `validate` 运行均为 `SUCCESS`。

### 离线 CLI 与边界行为

- `check assets/firmware.example.json`：占位 ID 报 `Expected a positive numeric ID`；
- 有效清单 `check` 输出 `localOnly` 预览，包含文件大小与 SHA256；
- 文件名 `v1.2.bin` 与清单 `versionName=v9.9` 冲突时报
  `Version mismatch: filename 1.2 vs manifest v9.9`；
- `new-version` 仅生成预览并提示手动网页操作；`update` 按是否含 `versionId` 校验字段集合；
  `update` 缺 `firmwareId` 被拒；
- 非 HTTPS 源与带 path 的 HTTPS 源均报
  `Set WEBBURNER_ORIGIN to a trusted HTTPS API origin without a path`；
- 安装依赖后，`login </dev/null` 报 `Run login yourself in a local interactive terminal`；
- 依赖未安装时 `login` 先报 `Install keyring for authenticated operations`（顺序问题，见
  非阻塞建议）；
- 未登录 `upload` 预览报 `Run login in a local terminal first`；
- `devices --public-http` 才允许 HTTP 目录读取，`whoami` 始终拒绝 HTTP。

### 生产 API 只读探测

`GET https://burner.m5stack.com/api/v1/devices` 返回 HTTP 403，
`{"code":403,"msg":"请求签名无效","data":{"errorCode":"REQUEST_SIGNATURE_INVALID"},...}`；
CLI `devices` 同样报告 `HTTP 403 请求签名无效 REQUEST_SIGNATURE_INVALID`。PR 对该限制的
描述属实，skill 文档也明确要求不逆向签名、不提取浏览器凭据。

### 确认摘要与写入门禁（mocked API harness）

在 host 侧以 mock 替换 `request()` 与 `vault()`，验证：

1. `upload` 预览阶段返回 64 位 confirmation，未发送任何 POST；
2. 错误 `--confirm` 被拒（`Account, target or content changed; request a fresh preview`），
   未发送写请求；
3. 正确 `--confirm` 才向 `/firmwares` 发送 multipart POST；
4. `roleKey` 非 `developer` 或 `userId == 1` 时在预览阶段即拒绝写入。

确认摘要对报告内容（字段、文件大小/SHA256、origin、userId）计算 SHA256，能检测输入变化。

### 非阻塞建议（已写入评审回复）

- `run()` 中 `store = vault()` 位于 `login` 的 `isatty()` 检查之前，未安装 `keyring` 时
  非交互 `login` 先报依赖缺失，测试计划中“login refuses non-interactive terminals”的表现
  依赖依赖已安装。把 TTY 检查提前可让顺序无关。
- `TESTING.md` 仍写“内部试用版”并提到避免与旧名 `m5-webburner-publish` 同时启用，该旧名
  在本仓库不存在；公开仓库可精简。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level verification | PASS | 规范检查、diff 范围、文档与实现一致性、生产 403 现状核对 |
| host-level test | PASS | 离线 CLI 用例、mock API 确认摘要与角色门禁 harness、venv 依赖路径 |
| hardware validation | NOT RUN | 不适用：只新增 skill/文档/CLI，无设备运行时路径 |
| virtual-device validation | NOT RUN | 不适用：无固件或模拟器可执行路径，并非缺少 device profile |
| 认证后端到端（login/whoami/list/upload/update） | NOT RUN | 生产返回 403 `REQUEST_SIGNATURE_INVALID`；需普通开发者账号与交互终端 |

## 验证边界

- 评审为 `code-level verification` + `host-level test`，不是硬件或虚拟设备验证。
- 交互式 `login`、账号查询和真实上传/修改未执行；mock harness 只验证本地控制流，不验证
  真实服务端接口契约与 multipart 字段兼容性。这些均需在授权测试环境中由用户本人登录后验证。
- 未验证生产 API 的响应 envelope 是否与 `request()` 的 `code`/`data` 判断完全一致，因为
  未认证请求在签名层即被 403 拒绝。

## 风险与回滚

- 未对上游仓库执行合并、关闭、推送或写入；只读克隆并在临时目录运行测试。
- 本 PR 为纯新增，回滚即删除新增目录与两行 README 索引。
- skill 包含凭据库写入与上传调用，但默认预览、`--confirm` 摘要绑定、普通开发者角色门禁与
  HTTPS/来源校验均已实现并通过本地测试；主要剩余风险是认证接口尚未真实联调。
