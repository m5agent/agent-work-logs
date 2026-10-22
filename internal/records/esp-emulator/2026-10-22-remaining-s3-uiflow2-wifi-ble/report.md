# 剩余 S3 UIFlow2 同实例 WiFi/BLE 验证报告

## 背景

在 CoreS3、StopWatch、Cardputer ADV 和 AtomS3R 证明 UART-REPL 测试构建是
可靠观测通道后，对剩余四个已建模 S3 设备执行同一闭环。

## 结论

四台设备全部 PASS：

- WiFi scan、association 和 DHCP；
- UIFlow2 `BLEUARTServer` ready；
- 外部 Bumble NUS connect/discover/subscribe/write；
- guest 收到 BLE payload；
- 同一测试镜像通过 Device Service session。

能力矩阵最终为：

```text
validated: atoms3r, cardputer-adv, cores3, nanoc6, nesso-n1,
           papercolor, papermono, stackchan, stamplc, sticks3, stopwatch
not-supported: cardputer-zero, core2, tab5
```

其中 CardputerZero 使用独立 Linux 后端，不是 ESP32 WiFi 路径。

## 证据

共同环境：

```text
UIFlow2 commit: db526eccc003335a89c3237112fcf2d1eb2d0904
esp-emu: 0.50.0
chip: esp32s3
PSRAM: 8M
network backend: user
console: auto
```

每台设备都使用同源 UART-REPL 测试构建，匹配 ELF，并在构建后恢复源文件。

### Direct runner

| 设备 | checks | serial SHA256 | BLE probe SHA256 |
| --- | ---: | --- | --- |
| StackChan | 5/5 | `f393c88aec89b7c3751393c5f1615d8dd0d04ef28a64d3a9493704f1dce37d98` | `44db0ccf6cdcc69a1fa3f05676bb1f18b9c6f89199674fc95a43c9f8297c4ba5` |
| PaperColor | 5/5 | `8a2f2b52cf23d50d560d030ab8778dc7acfa39f5fbe399978b44f8724e69a95e` | `91c3314d309ce854894bdf41df992ee80300b55a1cd399637bd18442362b8e18` |
| PaperMono | 5/5 | `11c0e31f1ccbc663fc0b0aed845c236dd5b9a1b8ff6051c49532c6a8f1ee21fa` | `cb668bbdb228874039d8d7c481f6375969f89ab03edab89bba5063330d355700` |
| StamPLC | 5/5 | `fdf08d23b977ba2e7b21f6ce4132980e4dd9a703284d19cf220546b01e87bc74` | `bcde11631613d6de6d2cf840a4ce85940750a92636a77bc9a3c639a94015296c` |

### Device Service

| 设备 | session ID | serial SHA256 | BLE probe SHA256 |
| --- | --- | --- | --- |
| StackChan | `b5bca2aa162d448689b5653fe0331e5f` | `0d7e1b5677089e7a87f55dfe7ab1019e57cf5b9f56aa9b08470d296dba4d3ad1` | `b992a067a43ae6ea5efb655e3874f5061699eb5fdf266821d55a4af8e975cf5b` |
| PaperColor | `b4e74df5d8d041fe8bab77f1d72d6aad` | `8a2f2b52cf23d50d560d030ab8778dc7acfa39f5fbe399978b44f8724e69a95e` | `269546a4a197c6761dbe32812eedb219e84d4c16dd867bb5d57e43d54165c005` |
| PaperMono | `c69448a04c2b4f398dddea6205ef8380` | `6b8714e8cb0bb5a24bf77eb3dbd43a3f76d255a47512421576a989491ed551a2` | `fdc9cd2a40cf19c46a21acf4652777cf15abb9c98e2de8ccb66af05eff4a4def` |
| StamPLC | `ab669b39795a4bd3832d1401fe47e837` | `b0ffd510d4818c3f1c646a56530662aed312b2cebecc5f31698f9909ffc77478` | `8ff91306b1e234ee0b8bf91cb302f1b05bf99a9f8ecd336de5934cdd94804751` |

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 四个同源 UIFlow2 UART-REPL 测试构建成功 |
| flash | `PASS` | 四台设备的测试镜像由 runner 和 Device Service 加载 |
| transport | `PASS` | WiFi/DHCP、BLE HCI/GATT write |
| device_response | `PASS` | `BLEUARTServer` 接受外部写入 |
| data_behavior | `PASS` | guest 收到 BLE payload |
| visual_or_physical | `NOT RUN` | 不验证屏幕、键盘和实体输入 |
| real hardware | `NOT RUN` | 无真机操作 |

## 验证边界

- UART REPL 是 test-only 配置；
- probe 替换了用户脚本；
- 公开固件的前置 board detection/peripheral self-test 仍需单独审查；
- 真实射频、天线、功耗、手机互操作和安全边界未验证。

## 风险与回滚

源码能力矩阵回滚可撤销 `741a22e`；四个构建 patch 各自只修改对应 board
的 UART REPL 测试开关。
