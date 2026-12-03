# M5GFX #460 `*BufferIndex` 改名与 `getVisibleBufferIndex()`

- 日期：`2026-12-03`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5GFX/pull/460>
- 源码版本：`m5stack/M5GFX @ 3cb3e1dffbe93b60a2eec810755a1656d027eaf9`（PR head）
  - base：`c2a27645fa7f5a55b93ff6c0928fb71d9e75d12c`（develop）
  - 分支：`dsi_visible_buffer_getter`，单个提交，7 个文件 +74/-25
  - 运行日状态：OPEN、MERGEABLE / CLEAN；39 项 CI 全部 SUCCESS
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；M5Unified 0.3.1
  （`fb20bf98`）；本机 Device Service 的 `tab5` 与 `cores3` profile（`esp32sim`，runtime commit
  `55fb180e`）；无实机

## 背景与改动范围

PR #458（2026-12-01 合入 develop）为 `Panel_DSI` 增加了 `setDrawBuffer()` / `setVisibleBuffer()`。
#456 的后续讨论指出：`setVisibleBuffer()` 的 `false` 同时覆盖“什么都没做”和“请求已记录但等待
刷新通知超时”，应用无法区分；同时 index 型 setter 与返回指针的 `getBuffer()` 容易混淆。

本 PR 做三件事：

1. `setDrawBuffer(size_t)` → `setDrawBufferIndex(size_t)`，
   `setVisibleBuffer(size_t)` → `setVisibleBufferIndex(size_t)`
   （`M5GFX.h:268,286`、`M5GFX.cpp:1321,1332`、`Panel_FrameBufferBase.hpp:78,102`、
   `Panel_DSI.hpp:75-76`、`Panel_LT8912B.hpp:115-116`、`Panel_DSI.inl:366`、
   `Panel_LT8912B.inl:1106`）。
2. 新增 `getVisibleBufferIndex()`：基类默认返回 `static_cast<size_t>(-1)`
   （`Panel_FrameBufferBase.hpp:107`），`Panel_DSI` / `Panel_LT8912B` 在
   `getPanelHandle() != nullptr && getBufferCount() > 0` 时返回 `_visible_buffer`
   （`Panel_DSI.hpp:77`、`Panel_LT8912B.hpp:117`），`M5GFX` 转发到检测到的 DSI 面板
   （`M5GFX.cpp:1343-1352`、`M5GFX.h:290`）。
3. 扩写 `setVisibleBufferIndex()` 的 `false` 两种情形、如何用 getter 区分超时与未变更、
   以及不要替换 DPI 事件回调的说明（`Panel_FrameBufferBase.hpp:80-107`、`M5GFX.h:269-292`、
   `Panel_DSI.hpp:80-83`、`Panel_LT8912B.hpp:118-121`）。

## 代码级核对

- **改名完整性**：在 PR head 全树 grep `setDrawBuffer\b` / `setVisibleBuffer\b`（`.h/.hpp/.cpp/.inl/.ino/.md`）
  除新名字外无命中；M5Unified 0.3.1 也不调用这两个 API。因此没有遗留调用点或示例需要同步。
- **是否破坏已发布 API**：`git show 0.3.1:src/M5GFX.h` 不含 `setDrawBuffer` / `setVisibleBuffer`，
  `git tag --contains e002025`（#458 的提交）为空，两个旧名字从未进入发布标签。改名只影响
  跟踪 `develop` 的代码（例如 #456 中已迁移到 #458 API 的 Tab5 固件需要机械改名）。
- **getter 语义**：`dpi_set_visible_buffer()` 只在成功切换或等待超时后写 `visible = index`
  （`Panel_DSI.inl:177-180`）；越界 / 空缓冲（`:141-147`）与 `draw_bitmap` 失败（`:166-172`）
  不改记录。因此文档“false 后 getter == 请求 index ⇒ 请求已被记录、等待超时”与代码一致。
- **单缓冲**：`_visible_buffer` 在 `init_dpi` 中置 0（`Panel_DSI.inl:354`、
  `Panel_LT8912B.inl:1058`），缓冲数 ≥1 时 getter 返回 0，与“0 after init, including
  single-buffer panels”一致。
- **CI**：`gh pr checks 460` 39/39 SUCCESS（含 host、Arduino 3.3.13/4.0.0、IDF 5.1.6/5.4.3/6.0.2、
  P4 与 P4 postv3/prev3 变体），结果见 `evidence/ci.txt`。

### 文档措辞与实现的边界差异（非阻塞）

`dpi_set_visible_buffer()` 的越界 / 空缓冲分支在 `waits_left = 0` 之前返回
（`Panel_DSI.inl:141-147`）。所以发生超时后，如果应用调用 `setVisibleBufferIndex()` 传入
越界 index 或空缓冲 index，待补等的 `waits_left` 仍在；而新增注释写的是
“with no intervening call for another index, even a failed one”
（`Panel_FrameBufferBase.hpp:86-88`、`M5GFX.h:274-275`）。该差异方向是“文档比实现更严格”，
不会导致错误行为；建议把措辞收窄为“another valid index”，或把 `waits_left = 0` 放到范围
检查之前，使实现匹配文档承诺。该路径无法在本次运行时验证：越界调用不改变待等状态，且没有
不替换回调就能稳定触发超时的手段。

## 构建与运行

构建目标与命令见 `evidence/build.txt`。三个 merged BIN：

| 用途 | 目标 | SHA256（merged） |
| --- | --- | --- |
| 2 块缓冲 + 回调替换 | Tab5 | `71162ffb…9eb6` |
| 默认单缓冲 | Tab5 | `8721081f…7aef` |
| 非 DSI 对照 | CoreS3 | `03b3328a…cce96` |

Device Service 运行流程：上传 merged BIN → 以 `tab5` / `cores3`、`esp32sim` 建会话 →
按串口标记抓 `frame.png` → 会话结束。探针只使用公开 API 和文档化的 `getPanelHandle()`。

## 逐项结果

| 检查 | 结果 | 观察 |
| --- | --- | --- |
| 初始化前哨兵 | PASS | Tab5：`getter=SIZE_MAX`；`setVisibleBufferIndex(0)=false`，getter 不变 |
| 初始化后初值 | PASS | 2 块与 1 块：`getter=0`，M5GFX 与 Panel_DSI 一致 |
| 越界拒绝 | PASS | index 2 / 7 / `SIZE_MAX`：false，0–1 µs，getter 保持 0 |
| 0→1 换页 | PASS | true，16,039 µs，getter=1，抓帧绿 |
| 同 index 重调 | PASS | true，0 µs，getter 不变 |
| 1→0 换页 | PASS | true，10,902 µs，getter=0，抓帧红 |
| 未变更 false 分类 | PASS | 越界 index 2：false，getter=0≠2 |
| 超时 false 分类 | PASS | 注册应用回调后 index 1：false，100,324 µs，getter=1=请求值 |
| 同 index 补等 | PASS | false，100,001 µs，getter 仍为 1 |
| 单缓冲 | PASS | getter=0；index 0 true、index 1 false（0 µs），getter 保持 0 |
| 非 DSI | PASS | CoreS3：getter=`SIZE_MAX`；两个 setter false；蓝/红帧正常 |
| 构建 / CI | PASS | 3 个固件构建通过；上游 CI 39/39 |
| 文档边界 | REVIEW | 见上文措辞差异 |

串口原文见 `evidence/serial-2buf.txt`、`serial-1buf.txt`、`serial-cores3.txt`；帧统计见
`evidence/frame-colors.txt`。

## 影响面与回滚

- 改动只涉及 `Panel_DSI` / `Panel_LT8912B` / 帧缓冲基类 / `M5GFX` 包装；非 P4 目标不编译
  DSI 实现，基类默认返回哨兵。
- 旧名字从未发布，不存在面向 0.3.1 用户的源码或 ABI 兼容问题；跟踪 develop 的下游需要
  机械改名。
- 回滚方式：revert 单个提交 `3cb3e1d`，旧名字与行为随之恢复。

## 未覆盖项

- 实机 Tab5 / ESP32-P4：`NOT RUN`（本机无该硬件）；作者正文中的实机数据只能视为作者自述。
- `Panel_LT8912B` 路径：`NOT RUN`（本机只有 Panel_DSI 的 Tab5 profile）。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + P4 rev3+ 的 VSYNC 提前通知：`NOT RUN`。
- 撕裂、实际帧率、PSRAM 带宽、跨核 / ISR 调用：`NOT RUN`。
- 回调绑定失败（`_refresh_bound == false`）时 `false` 的另一分支：`NOT RUN`。
