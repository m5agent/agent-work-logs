# QEMU GigaDevice QIO 启动断言修复报告

## 背景

M5Burner 热门固件抽样中，Bruce、WiFi CSI Radar 和 AdvanceOS 均在启动阶段断言重启。Bruce 与 CSI 的串口稳定显示：

```text
qio_mode: Failed to set QIE bit, not enabling QIO mode
assert failed: <cached disabled>:118
```

对应用镜像做段映射和反汇编后，断言参数可还原为：

```text
File: startup_funcs.c
Function: __esp_system_init_fn_init_flash
Expression: flash_ret == ESP_OK
Line: 118
```

## 根因

- ESP-IDF 对 GigaDevice `GD25Q64` 使用 status register 2：
  - `RDSR2 = 0x35`
  - `WRSR2 = 0x31`
  - QIE 为 status register 2 的 bit 1。
- QEMU `m25p80` 已有 Winbond status register 2 处理，但没有把 GigaDevice 纳入同一条路径。
- ESP-IDF 的 QIO 使能流程读不到刚写入的 QIE 位，`esp_flash_init_default_chip()` 返回非 `ESP_OK`，启动初始化函数随即断言。
- 这不是业务固件随机崩溃，也不是 PSRAM 或 WiFi 初始化失败。

## 修复

`patches/qemu-m5stack-peripherals/0016-gigadevice-status2-qio.patch`：

- `complete_collecting_data()` 的 `WRSR2` 路径支持 GigaDevice；
- `decode_new_cmd()` 的 `WRSR2` 路径接受 1 字节 status register 2；
- `RDCR_EQIO(0x35)` 对 GigaDevice 返回 status register 2，QIE 映射到 bit 1。

## 执行

- 使用本机 Device Service `/api/v1` 重复创建 Bruce、WiFi CSI Radar、AdvanceOS 会话。
- 使用修改后的 QEMU 工作树重建 `qemu-system-xtensa`。
- 未直接启动 QEMU runner，未执行 purge。

## 结果

| 固件 | 修复前 | 修复后 |
| --- | --- | --- |
| Bruce StickS3 | QIO 断言循环重启 | 不再断言；进入 LittleFS/SD 初始化，暴露下一个问题 |
| WiFi CSI Radar ADV | QIO 断言循环重启 | 不再断言；板型识别 14，渲染 `No networks.` |
| AdvanceOS | `vfs console` 断言 | 断言不再出现；后续发生整数除零 |

### 同版本回归矩阵

在同一版 QEMU 和 `/api/v1` 会话接口下复测 5 个固件：

| 固件 | QIO 失败 | 通用断言 | 结果 |
| --- | --- | --- | --- |
| Bruce StickS3 | 否 | 否 | 继续运行，LittleFS 格式化失败 |
| CoreS3 UserDemo | 否 | 否 | 有效 UI 首帧，平均亮度 185.61 |
| StopWatch User Demo | 否 | 否 | Launcher/表盘有效首帧，平均亮度 17.61 |
| AdvanceOS | 否 | 否 | 进入应用初始化后整数除零 |
| WiFi CSI Radar ADV | 否 | 否 | 有效非黑应用画面 |

该矩阵确认 QIO 修复不是单个固件的偶然结果，同时把下一层问题清晰分成了 Flash 文件系统和应用运行期两类。

## 验证

- QEMU 构建：`ninja -C .work/M5StopWatch-QEMU/build/qemu/build qemu-system-xtensa` 成功。
- `test_qemu_profiles.py`：`13/13 PASS`。
- `test_device_service.py`：`28/28 PASS`。
- 补丁反向应用检查成功。

## 后续问题

1. Bruce 的 LittleFS 格式化失败，需要检查 M5Burner 镜像的分区内容以及 QEMU 虚拟 Flash 的 guest 写路径。
2. AdvanceOS 的整数除零发生在应用初始化阶段，需要结合 ELF/源码继续定位。
3. 本次只证明模拟器启动链修复，不是真机结论。
