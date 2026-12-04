# M5GFX #461 Panel_DSI teardown (delete DPI panel and free buffers)

- 日期：`2026-12-04`
- 结果：`PARTIAL`（虚拟设备验证通过；实机、IDF 6.x 运行时、LT8912B 与失败分支 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#461](https://github.com/m5stack/M5GFX/pull/461)（英文，作者 ainyan03）
- 源码版本：`m5stack/M5GFX` base `5b12dd5`，head `a625d4c`，已合并为 `6d51af98`
- 环境：macOS arm64；arduino-cli 1.6.0；Arduino-ESP32 3.3.13 / ESP-IDF 5.5.6；
  本机 Device Service 的 `tab5` profile（`esp32sim`，720x1280 DSI，32 MiB PSRAM）；
  无实机

## 结论

未发现阻塞问题。在虚拟 Tab5 上，base `5b12dd5` 复现了 PR 描述的故障：销毁显示后 PSRAM
一点未归还，第二次 `init()` 报 `No free interrupt inputs for DSI_BRIDGE interrupt`。
PR head 上销毁会归还帧缓冲（1 块 1,843,548 B；2 块 3,686,764 B），第二次 `init()` 成功，
画面从红色变为绿色；连续 4 轮 create/draw/destroy 全部成功且每轮销毁后 PSRAM 完全一致。

PR 在验证收尾时（2026-12-04T05:13:09Z）被 lovyan03 合并，合并树与 head 完全一致；
按“已关闭条目不回复”的规则没有发布评论。

## 关键证据

- 构建/运行：4 个 16 MiB merged 镜像（base/PR 1 块/PR 2 块/4 轮循环），SHA256 见
  `evidence/build-info.txt`。
- 故障复现：base 串口 `DESTROY1 freed=0`，随后 `intr_alloc: No free interrupt inputs for
  DSI_BRIDGE interrupt`、`INIT2 ok=0`（`evidence/base-fb1-serial.txt`）。
- 修复：PR 1 块/2 块第二次 init 均成功，4 轮循环 PSRAM 每轮回到 33,551,440 B
  （`evidence/pr-fb1-serial.txt`、`pr-fb2-serial.txt`、`pr-loop-serial.txt`）。
- 画面：两次 init 后各抓一帧，720x1280 单色红/绿（`evidence/frame-analysis.txt` 与 4 张 PNG）。
- 宿主测试：`test/board_detect/run.sh` 34/34 通过（`evidence/host-tests.log`）。
- CI：head 上 38 pass / 1 pending / 0 fail（`evidence/ci-checks.txt`）。
- IDF 源码核对：5.5.6 的 DSI_BRIDGE 中断由 DPI panel 分配/释放；6.0/6.1 在 DMA2D
  copy handle 存在时拒绝删除（`evidence/idf-delete-checks.md`，code-level）。

## 文件

- `report.md`：完整报告、根因、非阻塞观察与边界
- `run.json`：结构化记录
- `evidence/`：串口、帧、帧分析、构建事实、host 测试、CI、IDF 源码核对
- `code/`：三个探针 sketch、Device Service 采集脚本、帧分析脚本、merge 脚本

## 未覆盖项

- 实机 Tab5（作者称已在 5.5.5 / 6.1.1 实机验证，本记录未复验）。
- IDF 6.x 运行时（`disable_dma2d` + 删除被拒 + LCD-off 分支）。
- `Panel_LT8912B` 路径（本机无该机型 profile/实机）。
- 失败分支：DCS 未送达、删除被拒、重检测时替换 panel。
- 面板真实 Sleep In/背光熄灭与残影是否消失（虚拟设备无法观察）。
