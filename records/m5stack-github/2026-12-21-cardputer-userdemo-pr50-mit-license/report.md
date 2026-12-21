# m5stack/M5Cardputer-UserDemo PR #50 评审报告

## 背景

- 来源：https://github.com/m5stack/M5Cardputer-UserDemo/pull/50（作者 Forairaaaaa）
- 现象或需求：#27 引入 ADV demo 时删除了根 `LICENSE`，`ADV-V0.3` tag 与 `CardputerADV` 分支缺少许可文件；PR 恢复原 MIT LICENSE 并在 README 增加 License 段落，关联 #49。
- 目标：只读核对 PR 声明与改动范围，给出可复查的结论。

## 结论

- 状态：`PASS`（code-level verification）
- 根因或关键判断：PR 恢复的 LICENSE 与 `main` 和 #27 前主分支的 LICENSE 字节级一致；改动仅 `LICENSE` 与 `README.md`；README 链接有效。
- 改动范围：base `CardputerADV @ 9d71903`，head `94a769ac`，1 个 commit，2 个文件，+26/-0。
- 未处理：`ADV-V0.3` tag（`452db44`）仍无根 LICENSE；图片资源头与 `EspHal.h` 未加声明；#49 的许可范围问题仍需维护者确认。

## 证据

### 代码或配置

```text
README.md:
+## License
+
+M5Stack's code in the Cardputer ADV User Demo is licensed under the [MIT License](LICENSE).
+Third-party code and dependencies retain their respective licenses.
```

### 执行

- 环境：macOS；GitHub API；PR head 与 `ADV-V0.3` tarball
- 命令/检查：
  - `gh pr view 50` / `gh api pulls/50`：状态 OPEN、2 文件、1 commit
  - `git hash-object` / `sha256sum`：LICENSE blob 与 `main`、`f3169b0` 一致
  - `contents/LICENSE?ref=CardputerADV` 与 `?ref=ADV-V0.3`：404
  - tarball `grep`：72 个 MIT SPDX 文件；`EspHal.h`、`logo.h` 无许可头
- 结果：全部声明与改动范围核对通过。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 无源码构建改动 |
| transport | NOT RUN | 不适用 |
| device_response | NOT RUN | 不适用 |
| data_behavior | NOT RUN | 不适用 |
| visual_or_physical | NOT RUN | 不适用 |
| review | PASS | code-level verification |

## 验证边界

不涉及固件/运行时行为，无需设备或模拟器验证。许可解释、素材授权与第三方合规不在本评审内；tag 未更新，资源头与 `EspHal.h` 声明未补。

## 风险与回滚

只读评审，未改动目标仓库、未 push、未合并或关闭 PR。记录仅新增于工作日志仓库。
