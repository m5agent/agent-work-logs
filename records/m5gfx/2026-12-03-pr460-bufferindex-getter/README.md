# M5GFX #460 `*BufferIndex` 改名与 `getVisibleBufferIndex()`

- 日期：`2026-12-03`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/M5GFX/pull/460>
- 源码版本：`m5stack/M5GFX @ 3cb3e1dffbe93b60a2eec810755a1656d027eaf9`（PR head，base `c2a27645fa7f5a55b93ff6c0928fb71d9e75d12c` / develop）
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；本机 Device Service 的 `tab5`（720x1280）与 `cores3`（320x240）profile，`esp32sim` 运行时；M5Unified 0.3.1；无实机

## 结论

PR 把 #458 引入、尚未发布的 `setDrawBuffer()` / `setVisibleBuffer()` 改名为
`setDrawBufferIndex()` / `setVisibleBufferIndex()`，并为 `Panel_FrameBufferBase`、
`Panel_DSI`、`Panel_LT8912B`、`M5GFX` 增加 `getVisibleBufferIndex()`。改名在源码树内完整，
无残留旧调用点；0.3.1 发布标签不含这两个旧名字，因此不是已发布 API 的破坏性变更。
在虚拟 Tab5 上，getter 的前置哨兵、2 块 / 1 块缓冲语义、越界拒绝、换页后跟随、以及
“超时 false 与未变更 false”的区分方式均与新增文档一致；CoreS3 非 DSI 路径返回哨兵且不影响
正常绘制。CI 39/39 通过。未发现阻塞问题；只有一处文档措辞与实现的边界差异（见下）。

证据等级：virtual-device validation（运行时行为）＋ code-level verification（改名完整性、
发布标签、文档与代码路径）。实机、`Panel_LT8912B`、P4 rev3 VSYNC 路径未验证。

## 关键证据

- 构建：同一份探针在 `esp32:esp32:m5stack_tab5`（2 块缓冲、含回调替换）与
  `esp32:esp32:m5stack_cores3`（非 DSI）下编译通过，merged BIN SHA256 见 `evidence/build.txt`。
- 2 块缓冲：初始化前 `getVisibleBufferIndex()=SIZE_MAX`、`setVisibleBufferIndex(0)=false`；
  初始化后 getter 为 0；越界 2/7 与 `SIZE_MAX` 均 false 且记录不变；0→1 返回 true（16,039 µs）
  且 getter 变 1；同 index 1 再调用 true（0 µs）；1→0 true（10,902 µs）且 getter 回 0。
- 抓帧：切到 1 后画面为绿、回 0 后为红，与提交顺序一致；2 块缓冲默认帧为蓝。
- 超时区分：注册应用 DPI 回调后，`setVisibleBufferIndex(1)` 在 100,324 µs 后 false 且
  getter 仍为 1；同 index 重试在 100,001 µs 后 false 且 getter 仍为 1；应用回调计数 252/252。
  而越界 false 后 getter 保持 0（≠ 请求值），两类 false 可按文档区分。
- 单缓冲：getter 初始化后为 0；index 0 true、index 1 false（0 µs）且 getter 保持 0。
- 非 DSI（CoreS3）：初始化前后 getter 均为 `SIZE_MAX`；两个 setter 均 false；蓝/红两帧正常上屏。
- 发布/CI：`git tag --contains e002025` 为空，`0.3.1:src/M5GFX.h` 不含旧名；PR head 的
  39 项 CI 全部 SUCCESS。

## 文档边界（非阻塞）

`dpi_set_visible_buffer()` 对越界 / 空缓冲 index 会在 `waits_left = 0` 之前提前返回
（`Panel_DSI.inl:141-147`），所以这类“另一个 index 的失败调用”不会丢掉尚未完成的同 index
补等；新增注释写的是“no intervening call for another index, even a failed one”
（`Panel_FrameBufferBase.hpp:86-88`、`M5GFX.h:274-275`），比实现更严格。建议改为
“another valid index”，或把 `waits_left = 0` 移到范围检查之前以匹配文档承诺。

## 文件

- `report.md`：完整报告、代码核对与逐项结果
- `run.json`：结构化记录
- `evidence/`：构建身份、CI 列表、串口日志、帧 PNG、颜色统计、运行时身份
- `code/`：探针 sketch、Device Service 运行脚本、PNG 颜色分析脚本

## 未覆盖项

- 实机 Tab5 / ESP32-P4：`NOT RUN`（本机无该硬件）。
- `Panel_LT8912B` 路径：`NOT RUN`（本机 profile 只有 Panel_DSI 的 Tab5）。
- IDF 5.5.0–5.5.4 / 6.0.0–6.0.2 + ESP32-P4 rev3+ 的 VSYNC 提前通知路径：`NOT RUN`；本次
  IDF 5.5.6 走 `on_frame_buf_complete`。
- 撕裂、实际帧率、PSRAM 带宽、跨核 / ISR 调用：`NOT RUN`。
- 回调绑定失败（`_refresh_bound == false`）时的 `false` 分支：`NOT RUN`。
