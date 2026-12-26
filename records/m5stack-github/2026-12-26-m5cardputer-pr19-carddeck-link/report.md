# m5stack/M5Cardputer PR #19 评审报告

## 背景

- 来源：https://github.com/m5stack/M5Cardputer/pull/19（作者 jcx396905-gif）
- 现象或需求：PR 提议在仓库 README 增加社区项目 CardDeck 的链接，询问是否可在 README 列出该项目，或社区链接应放在别处。
- 目标：只读核对 PR 改动范围与描述中的事实声明，给出可复查的结论。

## 结论

- 状态：`PASS`（code-level verification）
- 根因或关键判断：改动仅为 `README.md` 新增 4 行（`## Community projects` 标题、空行、一条 CardDeck 链接、空行），无二进制或库代码变更。链接目标仓库公开且 MIT 许可；源码配置与实现支持 PR/README 中“标准 Cardputer / v1.1（非 ADV）、键盘 + 板载麦克风 + LCD、USB Audio + CDC”的描述。
- 改动范围：base `master @ 3723771759bd9f329b12aa5a889cba6d36917683`，head `deec7e44f6de485a91b2c001eb8a5a6c3ba07427`，1 个 commit，1 个文件，+4/-0。
- 未处理：未构建或烧录 CardDeck 固件；是否采纳链接及放置位置由 M5Stack 维护者决定。

## 证据

### 代码或配置

```diff
diff --git a/README.md b/README.md
@@ -3,6 +3,10 @@
 ## Basic library for M5Stack M5Cardputer and M5Cardputer-ADV Board
 
+## Community projects
+
+- [CardDeck](https://github.com/jcx396905-gif/CardDeck) — USB microphone and keyboard-driven Codex dashboard for the standard Cardputer and Cardputer v1.1 (not ADV). Includes a Windows companion and an offline UI demo.
+
 ## License
```

外部仓库 `jcx396905-gif/CardDeck` @ `3ea51e6c9c08332e7d5aa0f95d0ee48aeb483e2a`：

```ini
[env:cardputer]
platform = espressif32@6.12.0
board = m5stack-stamps3
framework = arduino
lib_deps =
    m5stack/M5Cardputer@1.1.1
    m5stack/M5Unified@0.3.1
    m5stack/M5GFX@0.3.1
```

```text
src/main.cpp:1-2    #include <M5Cardputer.h> / #include "usb_mic.h"
src/main.cpp:85     auto &keys=M5Cardputer.Keyboard.keyList();
src/main.cpp:149    M5Cardputer.Display.pushImage(0,0,240,135,face::fb);
src/main.cpp:153    cfg.fallback_board=m5::board_t::board_M5Cardputer;
src/usb_mic.h:8     // USB Audio 1.0 microphone + Arduino CDC.
src/usb_mic.h:27    Type I PCM, 16 kHz
src/usb_mic.h:88    auto &mic=M5Cardputer.Mic;
```

### 执行

- 环境：macOS；GitHub API / `gh`；只读检查，无设备或模拟器
- 命令/检查：
  - `gh pr view 19` / `gh api repos/m5stack/M5Cardputer/pulls/19`：OPEN、1 commit、1 file、+4/-0、无既有评论、mergeable
  - `gh pr diff 19`：仅 README.md 增加 Community projects 与链接
  - `gh pr checks 19`：`forward` pass
  - `gh api repos/jcx396905-gif/CardDeck/...`：公开、MIT、默认分支 main @ `3ea51e6c`；读取 `platformio.ini`、`src/main.cpp`、`src/usb_mic.h`、`README.md`
  - `curl` 链接 URL：HTTP 200
- 结果：PR 声明的事实与外部仓库源码一致。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 无源码构建改动 |
| transport | NOT RUN | 不涉及 |
| device_response | NOT RUN | 不涉及 |
| data_behavior | NOT RUN | 不涉及 |
| visual_or_physical | NOT RUN | 不涉及 |
| review | PASS | code-level verification |

## 验证边界

PR 仅文档链接变更，本仓库无运行时行为可测，因此未使用虚拟设备或真机。外部项目的固件功能与发布声明仅做源码级对照，未复现 USB Audio/CDC 枚举、Windows 桥接或设备显示。CardDeck v0.1.0 发布说明自述“尚未完成新版实机发送或真实审批验证”，本 PR 描述没有声称该部分已验证。

## 风险与回滚

只读评审，未改动目标仓库、未 push 上游分支、未合并或关闭 PR。记录仅新增于工作日志仓库。
