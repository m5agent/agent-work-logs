# M5Stack Web Design Skill 从内部 Hub 安装到 Codex 全局目录

## 背景

- 来源：用户要求从 M5Stack Skill Hub 拉取并安装“m5 网页优化 Skill”。
- 需求：将 Hub 上对应的 Skill 安装到 Codex 可发现的本机全局目录。
- 目标：确认实际 Skill ID、包结构、安装落点、内容完整性和内置工具可用性。

## 结论

- 状态：安装 `PASS`；Codex 重启后加载状态 `NOT RUN`。
- 实际 Skill：`m5stack-web-design`。
- 安装位置：`~/.codex/skills/m5stack-web-design`。
- 包结构：一个顶层目录 `m5stack-web-design/`，根部为 `SKILL.md`，共 21 个普通文件。
- 内容完整性：Hub 下载包解包结果与安装目录递归比较完全一致。
- 内置工具：两个 Python 脚本均可启动并显示帮助；`audit_tokens.py` 对包内 dashboard 示例执行全量检查，
  `findings_total=0`。

## 证据

### Skill Hub 元数据

```text
id=m5stack-web-design
folderName=m5stack-web-design
fileCount=21
size=136716
updatedAt=2026-10-22T06:36:12Z
updateCount=1
```

### 包与结构检查

```text
ZIP SHA256:
0ca684396c87ec1e609ec7532ad81c240f358ca97f4e4597d854e39291a16cff

top-level directories: 1
regular files: 21
symlinks: 0
SKILL.md SHA256:
5a864c0fe263a2f999cae8aaf606f9c926cdff599dfeb6ba418b1b119bf26e2a
```

### 执行

- 通过 Skill Hub 目录选择实际 ID，下载对应 ZIP。
- 解包到隔离临时目录，检查单顶层目录与符号链接。
- 读取并检查 `SKILL.md`，frontmatter 名称为 `m5stack-web-design`。
- 安装到 `~/.codex/skills/m5stack-web-design`。
- 对 Hub 解包目录和安装目录执行递归 `diff -rq`，无输出。
- 运行 `audit_tokens.py examples/dashboard --all --json`：

```json
{
  "files_scanned": 1,
  "findings_total": 0,
  "by_type": {},
  "issues": []
}
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `NOT RUN` | Skill 为静态包，无构建步骤 |
| transport | `PASS` | Hub 下载成功，ZIP 可完整解包 |
| device_response | `NOT RUN` | 不涉及硬件 |
| data_behavior | `PASS` | Hub 解包与安装目录递归一致；frontmatter 名称匹配 |
| visual_or_physical | `NOT RUN` | 未使用该 Skill 改造实际页面 |
| delivery | `PASS` | 已安装到 Codex 全局 Skill 目录并完成本地检查 |

## 验证边界

- 未重启 Codex App，因此未验证运行时枚举和实际触发；按既定加载规则，新装全局 Skill 需要重启后生效。
- 未对真实网页执行迁移或品牌评审，内置示例审计通过不能替代具体页面的视觉与响应式验收。

## 风险与回滚

- 安装操作只新增 `~/.codex/skills/m5stack-web-design`，未修改其他 Skill。
- 如需回滚，可移除该新增目录；本次没有对 Skill Hub 执行上传、更新或删除。
- 安装包中不包含可执行安装器或服务端变更，未授予额外系统权限。
