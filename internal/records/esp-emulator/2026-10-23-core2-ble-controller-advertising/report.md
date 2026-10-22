# Core2 classic ESP32 BLE controller and advertising bootstrap 报告

## 背景

Core2 stock UIFlow2 的 WiFi 数据面已经接入 QEMU 和 Device Service，但 BLE
此前在 `btdm_app_ref_init` 首次读取 `0x3ff7120c` 时 panic。目标是继续使用
真实 guest NimBLE、VHCI 和 controller library，不通过 Python marker 或
伪造 HCI event 绕过固件。

## 根因与模型

### 缺失 BT RAM

QEMU classic ESP32 memory map 没有映射 `0x3ff70000-0x3ff7ffff`。该窗口包含
controller 共享 RAM 与控制页。最初仅映射 RAM 后，panic 消失，但
`active(True)` 卡在 `r_ld_read_clock`。

### Clock 与 busy handshake

ROM clock helper 通过设置 bit31 请求采样，并轮询直到 bit31 清除。
`r_ld_reset` 和 `r_rwble_reset` 还使用 bit30/31 完成控制握手。

模型提供：

- QEMU virtual clock 驱动的单调微秒计数；
- busy bit 立即完成；
- control register 的 `0x3ff71000` 与 `0x3ff71200` handshake；
- ROM 在 `0x3ff71004` / `0x3ff71204` 检查的 BT core identity。

### Controller reset

ROM 期望 `0x3ff71004 == 0x08000b00`、`0x3ff71204 == 0x08000900`。
缺少身份值会直接触发 `ld.c`/`lld.c` 的 `ASSERT_PARAM`。

### EA fine timer

`ea_prog_timer()` 检查 `0x3ff7100c` 的 fine-target-mask bit9。模型保留该
ready 状态，使 advertising enable 的 EA 插入流程完成。

## HCI trace

GDB 观测到真实的 guest 调用链：

```text
API_vhci_host_send_packet len=4
  01 03 0c 00                  HCI Reset
vhci_set_interrupt
cause_sw_intr
r_vhci_isr
hci_reset_cmd_handler
r_rwip_reset
```

NimBLE 随后继续发送 GAP 与 advertising 控制命令，最终 UIFlow2 打印：

```text
CORE2_BLE_ACTIVE True
CORE2_BLE_CONFIG
CORE2_BLE_ADVERTISE_BEGIN
CORE2_BLE_ADVERTISE_OK
CORE2_BLE_RESULT: PASSED
```

这说明 HCI reset 和 advertising command path 不是固定回包；guest 内 controller
task 确实执行了 reset 与 EA timer 配置。

## Device Service

新增：

- `M5_CORE2_RADIO_QEMU`，兼容旧 `M5_CORE2_WIFI_QEMU`；
- `runtime=qemu-ble`；
- `profile=core2-ble-advertise`；
- 仅 Core2 可用的严格 profile 校验；
- 与 `qemu-wifi` 共用的完整 flash-size/SHA/bootloader/partition/chip 校验；
- marker-based `/network` evidence；
- 同一实例 frame、QMP/QOM、serial 和 evidence ZIP；
- `not_claimed` 明确包含 external BLE peer/GATT。

## 验证

### Direct runner

`tests/uiflow2/core2_radio_probe/run_test.py` 新增：

- `--qemu`；
- `--rom-dir`；
- `--retry-after-main-failure`；
- 每个 attempt 的明确 PASS/FAIL 状态。

三次独立运行均最终 PASS：

```text
run 1: attempt 1 PASS
run 2: attempt 1 FAIL after main, attempt 2 PASS
run 3: attempt 1 PASS
```

retry 只处理已知 Core2 intermittent cache 启动问题，不改变 radio marker 的
PASS 条件。

### Device Service

通过 `/api/v1` 上传完整 16 MiB UIFlow2 probe，创建 `qemu-ble` session：

- 状态进入 `running`；
- BLE evidence 四项全 PASS；
- frame 为 320x240 PNG；
- QOM `/machine` 为 `m5core2-machine`；
- evidence ZIP 含 serial、frame、QOM、network evidence；
- stop 使用 `purge=0`，历史仍可读。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | patched QEMU 与 UIFlow2 probe 构建成功；平台 126/126 |
| flash | `PASS` | 完整镜像严格校验并隔离直载；非真机烧录 |
| transport | `PASS` | 真实 guest 调用 VHCI；GDB 观测 HCI Reset 到 controller |
| device_response | `PASS` | NimBLE active、GAP config、advertising command 成功 |
| data_behavior | `PARTIAL` | controller/advertising 状态建立；无外部 peer 或 ACL/GATT |
| visual_or_physical | `PARTIAL` | frame 抓取 PASS；probe 不绘制 UI |
| real hardware | `NOT RUN` | 无真机射频验证 |

## 验证边界

- 当前尚未建立 radio/air data plane；
- 没有外部 Bumble scanner、connection、GATT discovery/write；
- 没有证明广播包真的离开 QEMU；
- BR/EDR、加密、配对、多连接、低功耗睡眠和长稳性未覆盖；
- patch 依赖经典 ESP32 controller library 的内部寄存器行为，仍需验证多版本
  UIFlow2/ESP-IDF；
- 当前结论是 simulation-only，不是真机 PASS。

## 风险与回滚

- 回滚源码使用 `git revert 886c83ace6481b131524ffe44c5f79557449bd92`；
- 回滚运行态可 unset `M5_CORE2_RADIO_QEMU`；
- QEMU patch 应在 OpenMAC WiFi patch 之后 reverse apply；
- 无真机擦除、烧录或不可逆操作。
