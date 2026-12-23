# m5stack/M5-DLight PR #12：修正 README 中 Unit DLight 的失效文档链接

- 日期：`2026-12-23`
- 结果：`PASS`（host-level test：HTTP 链接状态与页面元数据核对；仅文档链接变更，虚拟设备/实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5-DLight/pull/12（作者 bobr-tools，外部用户，open，此前无评论）
- 源码版本：base `master` @ `211a3f3b12f8b522b60c0b738867db30f633cd0e`；PR head `cf086a330113a85149afc3f0cb301e2e75a8855f`
- 环境：macOS 主机；GitHub API + `curl`；无需设备或模拟器

## 结论

PR 声明属实。旧链接 `https://docs.m5stack.com/en/unit/dlight` 返回 HTTP 404，新链接 `https://docs.m5stack.com/en/unit/Unit_DLight` 返回 HTTP 200；新页面 h1 为 `Unit DLight`，标注 `SKU:U136`，描述使用 BH1750FVI 光照传感器，与仓库 SKU `U136/U134` 的产品一致。

PR 仅改动 `README.md` 第 11 行一条链接（+1/-1），无其他文件、无尾随空白。README 中另一条 HAT 链接虽为旧路径，但经 301 跳转到 `/en/hat/Hat_DLight` 后返回 200，仍可用。

## 关键证据

- 链接状态：旧 Unit 链接 404，新 Unit 链接 200；中文旧链接 `zh_CN/unit/dlight` 也为 404，新链接 `/zh_CN/unit/Unit_DLight` 为 200；HAT 旧链接 301 → 200。
- 新页面元数据：`<h1>Unit DLight</h1>`、`SKU:U136`、BH1750FVI（1 ~ 65535 lx，I2C）。
- PR 改动范围：`README.md` 1 个文件，+1/-1，head README.md 第 11 行已是新 URL，无尾随空白。
- 未覆盖残留：同一旧 Unit 链接仍出现在 5 个示例 `.ino`、`library.properties` 和 `src/M5_DLight.h`（中文旧链接也在示例注释中）；本 PR 只改 README，上述位置留待后续同步。
- 详见 `evidence/verification.txt`。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/verification.txt`：PR 元数据、diff、链接检查与残留清单
- `patches/`：不适用（仅评审）
- `code/`：不适用（仅评审）

## 未覆盖项

- 虚拟设备验证：`NOT RUN`，文档链接变更无运行时路径，未创建虚拟设备会话。
- 实机验证：`NOT RUN`，不涉及固件行为。
- 仓库其他位置（示例、`library.properties`、`src/M5_DLight.h`）的旧链接未改动，仍会指向 404。
