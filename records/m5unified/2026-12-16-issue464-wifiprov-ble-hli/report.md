# M5Unified #464 M5StickS3 WiFiProv BLE 启动循环报告

## 背景

- 来源：[m5stack/M5Unified#464](https://github.com/m5stack/M5Unified/issues/464)，作者
  `mlinaje`，2026-12-16T13:13:16Z 创建，状态 `OPEN`，无评论，英文正文。
- 现象：M5StickS3 使用 M5Stack Arduino board package 3.3.10 时，`WiFiProv.beginProvision`
  走 BLE 方案会立即出现 `HLI Magic mismatch: 3fc9f474, fadebead` 和
  `Guru Meditation Error: Core 1 panic'ed (LoadProhibited)` 并持续重启。作者使用官方
  Espressif `esp32` board package 2.0.18 的 `ESP32S3 Dev Module` 目标则正常；关闭 PSRAM
  和擦除 Flash 都不能解决。
- 目标：确定是否能在虚拟 StickS3 上复现并定位到可验证的根因，给出可执行的 workaround。

## 结论

- 状态：`PASS`（virtual-device validation + code-level verification）；实机 `NOT RUN`。
- 根因或关键判断：M5Stack core `3.3.10-a` 内置的 `WiFiProv` 缺少上游 arduino-esp32
  在 PR #12885 中加入的 `#include <esp32-hal-alloc-ble-mem.h>`。3.3.x 的 `initArduino()`
  在 `bleInUse()` 返回 false 时调用 `btMemRelease(BT_MODE_BLE)`，提前释放 BLE 控制器内存；
  WiFiProv 之后再启动 BLE 控制器就会在已释放内存上触发 HLI magic 校验失败和启动循环。
- 改动范围：本记录不修改 M5Unified/M5Stack core，不向上游 push。对作者的 workaround 是在
  sketch 顶部加入 `#include <esp32-hal-alloc-ble-mem.h>`；根本修复是 M5Stack core 跟随
  arduino-esp32 PR #12885 / 3.3.12+。

## 证据

### 代码或配置

M5Stack core `3.3.10-a`：

- `cores/esp32/esp32-hal-misc.c:349-355`：

```cpp
bool userOverriddenBtInUse = ((void *)btInUse != (void *)_btInUse_default);
if (!btClassicInUse() && !(userOverriddenBtInUse && btInUse())) {
  btMemRelease(BT_MODE_CLASSIC_BT);
}
if (!bleInUse() && !(userOverriddenBtInUse && btInUse())) {
  btMemRelease(BT_MODE_BLE);
}
```

- `cores/esp32/esp32-hal-bt.c:22,52-54`：

```cpp
bool _bleLibraryInUse = false;
__attribute__((weak)) bool bleInUse(void) {
  return _bleLibraryInUse;
}
```

- `cores/esp32/esp32-hal-alloc-ble-mem.h` 用 `__attribute__((constructor))` 把
  `_bleLibraryInUse` 设为 true。
- `libraries/WiFiProv/src/WiFiProv.cpp`（library version `3.3.10`）未包含
  `esp32-hal-alloc-ble-mem.h`；上游 `esp32:esp32@3.3.13` 的同文件第 32 行已包含。
- 上游修复：[espressif/arduino-esp32#12885](https://github.com/espressif/arduino-esp32/pull/12885)，
  commit `5992a0ebcee9c77057eb892de3eab78b48566a89`，合并于 2026-09-15；上游 3.3.10 发版于
  2026-06-05，3.3.12 发版于 2026-09-18。
- 作者对照的 2.0.18 源码中不存在 `bleInUse` / `btMemRelease` / `alloc-ble-mem` 机制，因此
  `2.0.18 + ESP32S3 Dev Module` 正常不能排除核心 3.x 的该问题。

完整源码摘录与 diff 见 `evidence/source-facts.txt`、`evidence/wifiprov-3310-vs-3313.diff`。

### 执行

- 环境：macOS arm64；arduino-cli 1.6.0；M5Stack core `3.3.10-a`；`m5stack:esp-x32@2601`；
  esp32sim 虚拟 StickS3（`device_id=sticks3`，`runtime=esp32sim`，8 MiB Flash）。
- 构建 FQBN：`m5stack:esp32:m5stack_sticks3:CDCOnBoot=cdc,PartitionScheme=huge_app,PSRAM=opi`。
- 变体 A（作者原始 sketch）：app 1,189,296 bytes，merged 8 MiB SHA-256
  `7b35dd4029bc3d762de25d8bfceaca561c680153b41da9cfeeb18b0334f5692e`。上传后创建虚拟
  StickS3 会话，串口 10 秒内出现 4 次 `Rebooting...`、5 次 `[INIT]`、8 行
  `HLI Magic mismatch: 3fc9f474, fadebead`、5 行 Guru Meditation。
  ELF 符号：`bleInUse` 为弱符号，`_bleLibraryInUse` 未被任何构造函数置位。
- 变体 B（同一 sketch 顶部加入 `#include <esp32-hal-alloc-ble-mem.h>`）：app 同为
  1,189,296 bytes，merged SHA-256 `9b42fd663c38e02da3240d197e9f55735fb5aa2c09bf09cf56f1390f4f8397ad`。
  相同虚拟设备 10 秒内只打印启动日志、`[INIT] Starting minimal WiFiProv BLE test...` 和
  `[BLE] Provisioning started.`；0 行 HLI mismatch、0 行 panic、0 次重启，会话保持
  `running`。

### 与作者日志的对照

- 相同的 HLI 地址与字符串：`HLI Magic mismatch: 3fc9f474, fadebead`。
- 回溯帧重合：`0x40376813`、`0x4037682d`、`0x403764c5`、`0x4203ee0f`。
- 差异：作者实机随后是 `Core 1 panic'ed (LoadProhibited)`；虚拟模型在相同 HLI mismatch
  后是 `Core 0 panic'ed (Interrupt wdt timeout on CPU0)`，地址/栈不完全相同，但启动循环
  现象与核心错误一致。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 两个变体均用 M5Stack 3.3.10-a 构建为 8 MiB merged 镜像；SHA-256 已记录 |
| flash | PASS | 虚拟设备会话从合并镜像成功启动并输出 ROM/应用日志 |
| data_behavior | PASS | exact 变体复现 HLI mismatch + 重启循环；workaround 变体输出 `[BLE] Provisioning started.` 且不重启 |
| virtual-device | PASS | esp32sim StickS3 A/B 对照，见 `evidence/serial-*-redacted.txt` 与 `evidence/session-summary.json` |
| hardware | NOT RUN | 没有实机 M5StickS3；真实 BLE 配网与手机端交互未执行 |
| code-level | PASS | 核心启动内存释放路径与 WiFiProv 缺失 include 的源码/diff/ELF 符号对照 |

## 验证边界

- 未在实机 M5StickS3 上验证，也未连接真实手机 App 完成 BLE 配网端到端。
- 作者环境为 Windows 11 + Arduino IDE 2.3.11；本轮为 macOS + arduino-cli 1.6.0，核心
  `m5stack:esp32@3.3.10-a` 与 WiFiProv 3.3.10 相同，但 IDE 插件/菜单打包未验证。
- 虚拟串口会把 ROM/UART 输出重复（每行出现两次），且 panic 类型与实机不完全一致；
  这是虚拟模型的观测边界。
- 没有验证 M5Stack 官方后续版本是否已合入上游修复；需要更新 core 后复测。

## 风险与回滚

- 本轮只读分析，未修改上游仓库，未关闭 Issue，未 push 代码；workaround 仅作为回复中的
  建议，未写入上游文件。
- 使用本机临时构建目录，发布记录中未包含本地路径或设备标识。
- 虚拟会话在取证后已停止并释放。
