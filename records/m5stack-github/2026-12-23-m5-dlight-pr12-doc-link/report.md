# m5stack/M5-DLight PR #12 评审报告

## 背景

- 来源：https://github.com/m5stack/M5-DLight/pull/12（作者 bobr-tools，外部用户）
- 现象：README 的 Unit DLight 文档链接 `https://docs.m5stack.com/en/unit/dlight` 在文档站改版后返回 404。
- PR 改动：将 README.md 第 11 行链接改为 `https://docs.m5stack.com/en/unit/Unit_DLight`。
- 目标：只读核对旧链接是否失效、新链接是否指向同一产品，并检查改动范围与残留。

## 结论

- 状态：`PASS`（host-level test）
- 判断：旧链接 404 属实，新链接 200 且页面为 `Unit DLight`（SKU:U136，BH1750FVI），与仓库 `U136/U134` 产品一致；PR 仅改一行链接，无额外影响。
- 改动范围：base `master @ 211a3f3`，head `cf086a3`，1 个 commit，1 个文件，+1/-1。
- 未处理：仓库内 5 个示例、`library.properties`、`src/M5_DLight.h` 仍引用旧 `/en/unit/dlight`（以及示例中的旧 `/zh_CN/unit/dlight`），均会 404；README 的 HAT 旧链接经 301 跳转仍可用。

## 证据

### 改动

```diff
-[Document & Datasheet - M5Unit-DLight](https://docs.m5stack.com/en/unit/dlight)
+[Document & Datasheet - M5Unit-DLight](https://docs.m5stack.com/en/unit/Unit_DLight)
```

位置：PR head `cf086a3` 的 `README.md:11`。

### 执行

- 环境：macOS 主机；GitHub API（`gh pr view` / `gh pr diff`）与 `curl`。
- 命令/检查：
  - `gh pr view 12 --repo m5stack/M5-DLight`：OPEN，无评论/评审，base `master @ 211a3f3`，head `cf086a3`，1 文件 +1/-1。
  - `curl` 状态检查：`/en/unit/dlight` 404；`/en/unit/Unit_DLight` 200；`/zh_CN/unit/dlight` 404；`/zh_CN/unit/Unit_DLight` 200；`/en/hat/hat_dlight` 301 → `/en/hat/Hat_DLight` 200。
  - 新页面内容：`<h1>Unit DLight</h1>`、`SKU:U136`、BH1750FVI（1 ~ 65535 lx，I2C）。
  - head tarball 检查：仅 README 链接为空缺旧链接的唯一修复点；旧链接仍出现在 5 个示例 `.ino`、`library.properties`、`src/M5_DLight.h`。
- 结果：PR 声明成立，改动最小且正确。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 无源码/构建改动 |
| transport | NOT RUN | 无运行时收发 |
| device_response | NOT RUN | 无设备交互 |
| data_behavior | NOT RUN | 无运行时数据路径 |
| visual_or_physical | NOT RUN | 无显示/外设行为 |
| review | PASS | host-level test：HTTP 链接状态 + 页面元数据 + diff/残留核对 |

## 验证边界

- 仅验证文档链接可达性与页面身份，不涉及固件或运行时行为，因此未使用虚拟设备或实机；这是仅有文档变更、无运行时路径，而不是缺少 device profile。
- 未检查文档站其他页面的链接，也未检查其他仓库中的旧链接。
- 仓库其余旧链接（示例、`library.properties`、`src/M5_DLight.h`）未在本 PR 中修复。

## 风险与回滚

只读评审，未改动目标仓库、未 push、未合并或关闭 PR。记录仅新增于工作日志仓库。
