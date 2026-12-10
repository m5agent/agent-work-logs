# PR #455 独立评审报告：Tab5 原版 98TAB5 与 M5TabOS 冷启动

## 背景与目标

PR #455 以证据页 `docs/evidence/2026-12-11-tab5-stock-98tab5-m5tabos/` 记录
98TAB5 1.3.0 与 M5TabOS 0.9.2 在 esp32sim `7dfcf70e`、Tab5 自动面板上的冷启动，
并更新 status/backlog/ledger/gap register/snapshot。评审目标：核对文档规则、声明与证据、
PPA 填充不符的归属，并在独立实例重跑关键会话，然后决定合并或退回。

## 核对结果

### 文档与许可

- 无固件二进制、无原始帧序列；三张 50% 缩图为文档插图（`docs/images/tab5-*.png`，
  PNG SHA-256 与 `summary.json` 记录一致），来源会话、旋转与缩放、版权说明齐备。
- 98TAB5 许可为作者自述 MIT（自有代码与独立实现的兼容 BIOS），第三方组件按作者声明；
  M5TabOS 为 MIT。提交材料只有文本、测量和哈希。
- `check_pr_scope.py` PASS；新增 evidence 76 KB（限 1 MiB），单文件 `summary.json` 58 KB
  （限 64 KiB）；无私有路径、IP、MAC 或序列号。

### 声明与证据

- 下载与规范化 SHA-256 与公开来源一致，98TAB5 另与作者发布的 `SHA256SUMS.txt` 一致；
  本地重新上传导入得到相同规范化哈希。
- 七个会话各 1 次 P4 应用加载、0 次后续复位、0 次 panic；帧均为 720 × 1280；
  所有会话在停机前取得 ZIP，`purge=0` 后历史可读、Flash 已释放。
- FAT16 会话停机后镜像哈希与输入一致；IDE 探针 telemetry 为 82 条 SDMMC 命令
  （其中 4 条未应答）、3896 字节读回、SPI SD 0 条命令、7 次 USB Host SETUP。
  评审在该行补记了"4 条未应答"。
- Camera/BLE/ESP-NOW/其它面板/浏览器/物理 Tab5 均标为 `NOT RUN`；新增的
  ESP-Hosted Bluetooth 缺口与 sidecar 关闭 `CONFIG_BT_ENABLED` 的构建脚本一致。

### PPA 填充不符的归属

M5TabOS 0.9.2 在启动时做一次填充自检：以 ARGB8888 `0xFF080C18`（RGB565 `0x0863`
按高位复制展开）填充 RGB565 输出并读回。串口记录
`preenchimento por PPA escreveu 0c18 em vez de 0863`，随后改用 CPU 清屏。

- 模型：`esp-periph/src/ppa.rs` 的填充分支按 `bits(tx_cm)/8` 从 `BLEND_FIX_PIXEL`
  低位直接取字节，RGB565 取低 2 字节（`0x18,0x0c` → `0x0c18`），不做格式转换。
- 硬件：ESP-IDF `ppa_transform` 示例同样以 RGB565 填充 ARGB8888 amber
  `0xFF,0xD0,0x00`，其硬件 golden 图边框为 RGB(255,211,0)；这与"把 ARGB8888 固定
  像素转换到输出格式"一致，模型则会写成 `0xD000`。IDF 文档还把
  `ppa_set_rgb2gray_formula` 明确用于 `ppa_do_fill`。
- 结论：属 esp32sim P4 PPA 填充模型缺陷，不是应用错误；PR 的 PASS 只覆盖回退路径。
  评审在 `runtime-model-gap-register.md` 增加 `Tab5：PPA 填充输出格式`（OPEN，
  含关闭条件和 IDF golden 链接），在 `project-backlog.md` 增加待办，并在证据页与台账
  标注该归属。未在本次修改 esp32sim。

### 独立重跑

同一平台基线 `b389de28`、esp32sim `7dfcf70e`、P4 可执行文件 `970e9ec4…`，
另起 Device Service 实例（独立状态目录、回环端口、独立控制凭据），
`runtime_variant:"auto"`、`network:null`、`ttl_seconds:240`、`storage:null`：

- 98TAB5 无卡：18.663 秒出现缺盘帧，`166763d0d89cfbaf…` 与 PR 三个会话完全相同；
  串口 `pc98tab5`、`1.3.0`、`Calling app_main()`，16 MB Flash、32 MB PSRAM、P4 rev0 ROM。
- M5TabOS 离线：欢迎页 8.450 秒 `d0a7aeddfcd4…`；向导翻页后离线选项
  `4533a6767895…`；约 16.0 秒进入主页（`Início` + 状态栏，PNG 与 PR 不同，因为
  mesh 连线逐会话随机；同会话内稳定，返回后一致）；点按 `(450,313)` 进入 `Ajustes`，
  帧 `cbf7604547d92baf…` 与 PR 完全一致；点按 `(360,1245)` 返回主页。
- 两轮均只加载一次 P4 应用，串口仅一条 `rst:0x1 (POWERON)`，crash 接口 `no_evidence`。

## 改动

评审提交 `e3f315ca`（rebase 到 `d8e29711` 后）随 PR 合并：

- `docs/runtime-model-gap-register.md`：新增 PPA 填充输出格式缺口；
- `docs/project-backlog.md`：新增 PPA 填充待办；
- `docs/validation-ledger.md`：标注 PPA 归属、补记独立复验；
- `docs/evidence/.../README.md`：链接缺口、补记 SDMMC 未应答数；
- `docs/project-snapshot.md`：重新生成。

## 检查

```
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_docs*.py'   # 51 OK
python3 platform/tools/project_snapshot.py --check                                            # OK
python3 platform/tools/runtime_coverage.py --check                                            # OK
python3 platform/tools/peripheral_catalog.py --check                                          # OK
python3 platform/tools/qemu_profiles.py --check                                               # OK
git diff --check                                                                              # OK
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD                       # PASS
gh pr checks 455                                                                              # platform-contracts / network-namespace-policy PASS
```

合并后在同一树（`09ec7740`）复核 docs 契约与快照检查仍通过。

## 未覆盖项与风险

- 物理 Tab5、真实 PC-98 系统盘、带 FAT16 的菜单与 F11 路径本轮未重跑（任务只要求
  无卡冷启与 M5TabOS 交互）；PR 内的对应结果沿用实现者会话。
- 98TAB5 的 State Save、IDE 引导块、镜像选择页未在本次重跑覆盖。
- M5TabOS 串口持续打印 `temperature_sensor: Exceeding temperature measure range.`，
  两轮均出现且不影响画面；可能来自未校准的内部温度传感器，未作判定。
- PPA 填充修复、C6 Bluetooth sidecar、CSI 仍需各自专项。
- 回滚：本次只有文档和证据，回滚即恢复合并前 `main`（`d8e29711`）。
