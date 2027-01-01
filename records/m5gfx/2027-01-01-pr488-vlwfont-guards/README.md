# M5GFX #488：VLWfont 查找防护与卸载/加载失败状态复位评审

- 日期：`2027-01-01`
- 结果：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；实机 `NOT RUN`，OOM 注入 `NOT RUN`；抓取时 PR CI 35 pass / 3 pending）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#488](https://github.com/m5stack/M5GFX/pull/488)
  「VLWfont: guard getUnicodeIndex and reset state on unload or load failure」，
  作者 `ainyan03`，英文，OPEN；处理前 comments / reviews 为 0 / 0
- 源码：PR head `21487146142b1e92a330f6b6765f58cd8ba1a48e`
  （base `develop` `6af6163f75af2117a869dcd0f9178298c6a10b1d`；2 文件，+35/-15）
- 环境：macOS arm64；Apple clang 21.0.0（host ASan）；ESP-IDF v6.1（esp32s3）；
  Device Service `sticks3` profile（`esp32sim`，ESP32-S3-PICO-1-N8R8，ST7789P3 135x240）

## 结论

PR 描述的三项改动均与实现一致，未发现阻塞合并的问题：

- `VLWfont::getUnicodeIndex()` 在 `gUnicode == nullptr`、`gCount == 0`、`lower_bound`
  返回 `end`、或输出指针对空时不再解引用/写空指针；未命中时不再改写 `*index`。
- `VLWfont` 标量字段默认初始化；`unloadFont()` 清空 `gCount` 与全部字体度量；
  `loadFont()` 先释放旧状态，检查空 `data`、24 字节头与 28 字节字形表短读，分配/读失败
  统一清理，并在全部加载完成后才置 `_fontLoaded = true`。
- 换 `DataWrapper` 重新加载会关闭旧 wrapper；同一 wrapper 经 `seek(0)` 重新加载保持不关闭。

证据等级：`virtual-device validation`（esp32sim StickS3）＋ `host-level test`（ASan A/B）＋
`code-level verification`。`hardware validation`：`NOT RUN`。

- host ASan：head 12/12 通过；base 在默认构造 `VLWfont` 的查找（空 `gUnicode`）、
  找到字符但 `index == nullptr`、`loadFont(nullptr)` 上分别 SEGV（`lgfx_fonts.cpp:1994/1996/2033`）；
  base 还确认了未命中改写 `*index`、失败加载残留旧表/旧 `_fontLoaded`、截断字形表被当作成功、
  旧 wrapper 未关闭等缺陷。正常字体渲染哈希 base/head 一致（`52fe8d45`）。
- 虚拟 StickS3：head `PR488 SUMMARY fail=0`、`DONE`；base `PR488 SUMMARY fail=25`（查找未命中改写
  index、zero-count/失败重载残留度量与表且不关 wrapper、截断字形表返回 true、换 wrapper 未关旧
  wrapper），base/head 正常字体渲染哈希与最终画面 SHA256 一致。
- 非阻塞说明：`VLWfont::loadFont()` 仍假定调用前 wrapper 位于偏移 0（`LGFXBase::load_font`
  已在调用前 `seek(0)`，`BFFfont::loadFont()` 内部也 `seek(0)`）。直接对同一 wrapper 不 `seek(0)`
  重载时，head 返回 false 并关闭 wrapper；base 会继续读尾部 bitmap 当字形头并返回 true。可考虑在
  `loadFont()` 起始处 `seek(0)` 或明确写出该契约。

## 关键证据

- PR 元数据、diff、CI：`evidence/pr488-metadata.json`、`evidence/pr488.diff`、
  `evidence/ci-summary.txt`（抓取时 35 pass / 3 pending，0 fail）
- 构建与镜像 SHA256：`evidence/build-summary.txt`
- host ASan 对照：`evidence/host-summary.txt`、`evidence/host/head-full.txt`、`evidence/host/base-full.txt`
- 虚拟设备：`evidence/device-summary.txt`、`evidence/device/{head,base}/`
- 实时设备 profile：`evidence/device-profile.txt`（本机 45 个 profile，`sticks3` 可用）

## 文件

- `report.md`：完整评审报告、代码位置、复现步骤与边界
- `run.json`：结构化记录
- `evidence/`：PR 元数据、diff、CI、构建、host 与虚拟设备串口/帧
- `code/`：host ASan 测试、ESP-IDF 固件探针与脱敏设备运行脚本

## 未覆盖项

- `hardware validation`：`NOT RUN`；无实体 StickS3，未在实机上加载 VLW 字体。
- 分配失败（`heap_alloc*` 返回空）路径：仅代码级核对，未在 host 注入 OOM 或在设备上强制分配失败；
  `NOT RUN`。
- ESP-IDF / Arduino 多版本多目标构建矩阵：本地只构建 ESP-IDF v6.1 esp32s3，其余由 PR CI 覆盖
  （抓取时 35 pass / 3 pending）；`NOT RUN` 本地逐项复跑。
- 其他虚拟设备 profile：未运行；本次逻辑与面板/机型无关，StickS3 覆盖了真实面板渲染路径。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/488#issuecomment-8272806667>（1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）
