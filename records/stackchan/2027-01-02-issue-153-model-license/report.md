# 完整报告：StackChan #153

## 背景

外部用户 `atinfinity` 在 https://github.com/m5stack/StackChan/issues/153 询问：
其个人浏览器版 StackChan 模拟器希望使用 `app/assets/stack_chan_model.glb`，但发现
`app/README.md` 引用的 `LICENSE` 与 `THIRD_PARTY_NOTICES.md` 在 `app/` 中都不存在。
具体问题为：(1) 该模型是否也按 MIT 许可；(2) 是否可在署名后放入自己的仓库；
(3) 能否把两个缺失文件补到 `app/`。

条目状态：OPEN，0 条评论，作者为外部用户，无 m5agent 或组织成员回复，因此需要回复。
书写语言为英文，回复使用英文。

## 代码与产物核查

基线：`m5stack/StackChan` main `5832c4816a51861735958ec8332057be32db6083`（112 个提交，
完整拉取历史后检查）。

1. 仓库根目录没有 `LICENSE`、`THIRD_PARTY_NOTICES.md` 或其他许可文件，根 `README.md`
   也没有许可段落。
2. `app/` 顶层只有 `README.md`、`analysis_options.yaml`、`android`、`assets`、
   `devtools_options.yaml`、`ios`、`lib`、`pubspec.yaml`、`test`，没有 `LICENSE` 或
   `THIRD_PARTY_NOTICES.md`。
3. 主分支历史中从未出现过这两个文件；仅存在 `firmware/LICENSE`、`firmware/main/hal/drivers/`
   下各驱动的 LICENSE、`firmware/main/stackchan/song/NOTICE`、`server/LICENSE`、
   `remote/code/LICENSE`。`firmware/`、`server/`、`remote/code/` 的 LICENSE 均为
   `MIT License, Copyright (c) 2026 M5Stack Technology CO LTD`。
4. `app/README.md:351-358` 写明 M5Stack 编写的源码采用 MIT，链接 `LICENSE`；
   同时说明打包资源与第三方依赖可能另有条款，链接 `THIRD_PARTY_NOTICES.md`。
   该段落由 `eff0d6b5`（2026-10-22，`feat(app): prepare 1.2.8 release for open source`）
   加入，该提交未新增这两个文件。
5. `app/pubspec.yaml:1-2` 带 SPDX 头（`2026 M5Stack Technology CO LTD`、`MIT`），
   app 源码大量 Dart 文件也带同类 SPDX 头；这些只说明源码许可，不说明模型文件条款。
6. `app/assets/stack_chan_model.glb` 早于前述提交加入（`e8b9973`，2026-04-29）。
   GLB 文件为 glTF 2.0，长度 3,314,604 字节，SHA-256
   `1b3d5014466a3f553016a6360cc012bb6f75d473be3d700807a89c8394911afd`；
   JSON chunk 的 `asset` 仅含 `generator: Khronos glTF Blender I/O v5.0.21` 与
   `version: 2.0`，无 `copyright`、`license`、`author` 或 `extras` 元数据。
7. 模型在 app 中的引用位置：`app/lib/view/util/stack_chan_rotary_robot_box.dart:139`、
   `app/lib/view/util/stackchan_robot_box.dart:137`。

## 结论与回复边界

- 仓库现状可以确认：许可段落所链接的两个文件缺失，模型自身与仓库都没有给出其许可条款。
- 模型是否属于 MIT、能否再分发属于维护者/法务的许可决定；回复不能替维护者确认或授权。
- 最小修复是维护者补上 `app/LICENSE`（覆盖 M5Stack 编写的源码）与
  `app/THIRD_PARTY_NOTICES.md`，并在后者中写明 `stack_chan_model.glb` 的真实来源与条款。

## 证据等级与限制

- 证据等级：`code-level verification`（固定 commit 源码、git 历史、文件查找与 GLB 元数据解析）。
- 硬件 `NOT RUN`：问题不涉及硬件行为。
- 虚拟设备 `NOT RUN`：本机 Device Service 实时列表存在可创建的 `stackchan` profile
  （`esp32sim`、`supported=true`、`creatable=true`），但被问的是静态许可文件与模型元数据，
  没有可复现的运行时行为。
- `NOT RUN`：未作法律判定，未联系模型原始作者，未改动上游仓库、未关闭 issue。

## 回复策略

英文单条回复，结构为 结论 → 证据等级 → 文件位置与元数据 → 未覆盖项；回答作者三个问题时
明确说明无法从仓库确认模型许可、不能代为授权，并建议由维护者补充缺失文件与模型条款。
