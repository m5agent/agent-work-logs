# README 参考项目栏恢复

- 日期：`2026-10-22`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户发现 README 精简时误删“参考项目”栏
- 源码版本：`m5agent/m5stack-esp-emulator @ 9ca5c476beb8cab97b31bce1ee880540df8e0c7d`
- 环境：本地仓库与 GitHub 远端；文档改动

## 结论

已从 README 精简前的历史版本恢复完整的“参考项目与致谢”栏，并保留当前
精简 README 的结构。参考项包括 M5StopWatch-QEMU、esp-emulator、
Espressif QEMU、UIFlow2、M5GFX/M5Unified、CardputerZero 和 Linux 驱动
资料等。

## 关键证据

- `git show 9e9e57a^:README.md` 中恢复的原始栏内容；
- README 本地相对链接检查无缺失；
- `git diff --check` 通过；
- GitHub 推送成功，CI 待完成或已完成的状态另见 run.json。

## 文件

- `report.md`：变更说明
- `run.json`：结构化记录
- `evidence/restored-section.md`：恢复的栏内容

## 未覆盖项

- 这是文档修复，不涉及运行时或硬件验证；
- 外部项目链接未逐一联网做可用性探测。
