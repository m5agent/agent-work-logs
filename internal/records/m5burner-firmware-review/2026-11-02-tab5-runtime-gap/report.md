# Tab5 PC 1.3.0 审查失败归因报告

## 背景

用户审核 `Tab5 PC 1.3.0` 时，审查服务在创建 session 前直接报：

```text
虚拟设备能力匹配失败：device tab5 is not creatable
```

错误文本列出了 SC2356 CSI、ES8388/ES7210 I2S、USB Host、ST7123、SDIO 等一长串
Tab5 partial 边界。

## 第一次执行：部署资产缺失

实时 `/devices` 返回：

```text
supported=true
backend_ready=false
creatable=false
peripheral_status=partial
missing_runtime_files=[
  "platform/.cache/firmware/tab5-c6/network_adapter-v2.12.6.bin"
]
```

同一主机另一 checkout 已有该文件。复制到 Device Service 当前 worktree 的 ignored
cache 后：

```text
size: 1274368 bytes
sha256: 38669a215f8b290ec53bbbaeda154a77c8ab276c5deeb6beb85248e95986d554
backend_ready=true
creatable=true
missing_runtime_files=[]
```

这一步没有修改设备能力、没有放宽 `creatable` 判定，也没有改固件。

## 第二次执行：真实启动并崩溃

源 BIN：

```text
sha256: 54db530a53600ca2a878d1b5bb5611dfdb8c7a7e0eae09d69fafebce098f3f02
size: 3219456
```

组合后的 16 MiB virtual Flash：

```text
firmware_id/sha256: 7a0b8b09a55f23a780b04835e9cc2cd10d1138849bbfeb40fd67cbacea79ddde
session: 8f9bdd2592e74d14b1a2aa4f994466fc
```

C6 network adapter 正常启动：

```text
ESP-Hosted-MCU Slave FW version :: 2.12.6
Transport used :: SDIO only
host reset handler task started
```

P4 端未打印第一条应用日志，持续出现：

```text
Guru Meditation Error: Core 1 panic'ed (Load access fault)
MEPC: 0x401ecc8e
MTVAL: 0x00000038
Rebooting...
```

公开源码 `tab5_386.ino` 的启动顺序是：

```text
M5.begin(cfg);
audio_setup();                 // M5.Speaker.begin()
Serial.printf("Tab5 PC ...");
kbd_begin();
usb_kbd_setup();
...
sd_mount();
```

当前没有 `Tab5 PC` 应用日志，说明崩溃位于 `M5.begin()` 或紧接着的
`audio_setup()`。目录已声明 ES8388/ES7210 I2S 寄存器和 PCM endpoint 缺失，后续还会
访问未建模的 USB Host、SDIO 与 CSI。该失败不能归因固件。

## 服务修复

`firmware-review-service` commit `56bbe9f`：

1. `creatable=false` 时优先显示 `missing_runtime_files`，不再把无关的 partial
   warnings 拼成失败原因。
2. 已知 partial 设备在应用日志/首帧前崩溃时，输出
   `E_SIM_MODEL_GAP / SIM_PARTIAL`，保留固件、session 和串口证据。
3. 完整设备模型仍沿用原 `E_SIM_APP_CRASH / FAIL` 路径，避免放宽真正固件崩溃。

修复后同一任务在 `13.2 s` 内完成：

```text
status: manual_review
lane: SIM_PARTIAL
passed: false
error_code: E_SIM_MODEL_GAP
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 服务 Python compile、`git diff --check` |
| flash | `PASS` | 精确源 BIN SHA 与大小匹配；16 MiB virtual Flash 生成 |
| transport | `PASS` | P4 UART、C6 network-adapter UART、hosted bridge 启动 |
| device_response | `PARTIAL` | P4 进入应用，但在首个应用日志前 panic；C6 hosted slave 正常 |
| data_behavior | `NOT RUN` | 无首帧、触摸或 PC 模拟功能证据 |
| classification | `PASS` | 最终稳定为 `SIM_PARTIAL / E_SIM_MODEL_GAP` |
| physical hardware | `NOT RUN` | 未执行 |

## 剩余工作

- 最小可行闭环是补齐 P4 I2S/PCM endpoint，确认固件能否越过 `audio_setup()`。
- 之后按启动顺序补齐 USB Host、ST7123 控制器级触摸和 SDIO block backend。
- 要获得源码级 panic 定位，需要与该 BIN 完全匹配的应用 ELF；参考 UIFlow2 ELF
  SHA `b02f8504…` 与当前固件 `f287fad2…` 不匹配，`esp-emu` 已关闭 firmware
  interception。

## 回滚

回退服务 commit `56bbe9f` 可恢复旧归因；删除复制的 ignored C6 image 会让 Tab5
重新变为 `backend_ready=false`，不影响仓库源码或其他设备。
