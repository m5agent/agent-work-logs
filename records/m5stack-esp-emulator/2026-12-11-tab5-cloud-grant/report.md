# 报告：Tab5 云端授权启动撤权

## 现象与来源

平台 `b3799f02` 及此前基线、运行时 `380d20b2` 上，官方 UIFlow2 Tab5 v2.5.5
（M5Burner 输入 SHA-256 `979fb10c…`）的默认会话启动即输出
`[emu] cloud egress revoked: executable_flash_modified`，`cloud_egress` 为
`revoked`，只剩本地 Wi-Fi。复审记录误判为 P4 启动写入。

## 根因

C6 侧车镜像分区为 nvs、otadata（`0xd000`、`0x2000`）、phy、`ota_0`、`ota_1`，
无 factory，出厂 otadata 全 `0xff`。IDF v5.4.2
`bootloader_utility.c` 的 `bootloader_utility_get_selected_boot_partition`
在无 factory 且 otadata 无效时选择 OTA0，并由 `set_actual_ota_seq` 擦除、
写入 `ota_seq=1`、`ESP_OTA_IMG_VALID`。运行时
`Measurement::hosted_radio` 把 `(type=1, subtype=0)` 当作可执行 Flash 测量，
且 `run_cosim_on` 让 P4 与 C6 共用同一 `Grant`，因此该合法启动写入撤权。
P4 镜像无 otadata 分区，启动期不写 Flash。

## A/B 证据

同一官方镜像与 C6 资产，修复前运行时 `7d29ed94` 的 P4 二进制 `4898c6f2…`：

| otadata | 日志 |
| --- | --- |
| 出厂擦除 | `[c6] I (76) boot: Set actual ota_seq=1 in otadata[0]`、`[emu] cloud egress revoked: executable_flash_modified` |
| `ota_seq=1`, `ESP_OTA_IMG_VALID`, IDF CRC | 仅 `Loaded app from partition at offset 0x10000`，无撤权 |

另用 380d20b2 的临时偏移诊断构建复现写入范围 `0xd000..0xe000`。

## 修复

- fork `esp-soc/src/net/flash_watch.rs`：`hosted_radio` 只测量启动区与全部应用槽，
  排除 OTA 选择扇区；选择只能落在已测量的槽，不引入未测量代码。
- fork `esp32p4/src/bus.rs`：新增共享租约回归，C6 选择写入不撤 P4 授权，
  P4 应用槽写入撤双方。
- 平台 `cloud_flash_measurements` 同步排除 otadata，更新 API 文档、NET-09 与台账。
- 运行时锁 `02de5f9e…`（基于 `7c361c21…` 的 m5/main）。

## 执行

- Rust：`esp-soc` 3 项、`esp32p4` 1 项窄回归通过；clippy native/wasm 通过；
  `cargo test --release --workspace -- --include-ignored --skip external_`
  为 2328 passed / 0 failed（8 个 ROM，含 S31；按仓库脚本补齐 P4/USB-MSC/
  ESP-Hosted 资产）。
- 平台：`2685` 项 `OK (skipped=11)`（Node v22.23.5）；四个 validator、
  `npm run test:contracts`、`check_pr_scope.py` 均通过。
- 设备：自有端口 Device Service，`program_mode: "uiflow-live"`，省略 `network`。
  修复后运行时 `02de5f9e…`（二进制 `88ab694e…`，P4 `5251bbfd…`）：
  Tab5 默认 `granted` + `TAB5_MQTT_REPLY 20020005`；Tab5 写空闲 OTA 槽
  `granted → revoked`；CoreS3/NanoC6 默认 `granted` + `20020005`。
  测试镜像保留官方启动区/factory 字节，在 `0xff0000` 追加 64 KiB 空 `ota_0`，
  摘要仅登记在本轮策略副本。

## 未覆盖与风险

物理 Tab5/C6、真实云端配对与云端下发、WebREPL、Tab5 复位后重连/授权保持
`NOT RUN`。主机 Node v26 移除 `--experimental-default-type=module`，平台套件
需 Node 22；未改动仓库对该参数的调用。

## 回滚

回退平台 #454 与 fork #60 即可；单独回退平台锁会进入 `backend_not_ready`。
