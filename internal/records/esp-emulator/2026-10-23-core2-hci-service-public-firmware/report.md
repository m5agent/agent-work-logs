# Core2 HCI GATT Device Service 与公开固件 intake 报告

## 背景

Core2 HCI-offload runner 已经通过外部 Bumble peer 验证双向 GATT，但此前
只在 direct runner 可用。用户要求把它接入 Device Service，并开始使用公开
固件而不是只验证自制 probe。

## Device Service 实现

新增 profile：

```text
runtime=qemu-ble
summary.profile=core2-hci-gatt
```

生命周期：

```text
upload complete 16 MiB image
  -> create firmware
  -> create session
  -> start Bumble probe
  -> start QEMU with UART1 chardev
  -> guest BLE ready
  -> peer scan/connect/NUS subscribe/write
  -> guest RX + notify ACK
  -> peer PASS
  -> session running
  -> collect frame/QOM/network/evidence
  -> stop purge=0
```

`/network` 返回：

```text
kind=m5stack-qemu-ble-hci-gatt-proof
status=PASS
```

checks 同时覆盖：

- `CORE2_HCI_BLE_READY`
- `CORE2_HCI_BLE_RX`
- `CORE2_HCI_BLE_ACK_SENT`
- external peer found/connected/GATT/subscribed/write/notify/pass

## Device Service 验证

session：

```text
e54f9bc821c44f90937d0883c1d74218
```

结果：

- state 从 `flashing` 进入 `running`；
- network evidence `PASS`；
- serial bytes `732`，SHA256
  `0d867c1547c41210e7b7b2cdb5f5e44bb7c4da6dc44d0ebd785a4655be85c67d`；
- peer log bytes `383`，SHA256
  `d8b34bbde889d6d3793f99cf0cdfa05ed4e1530e9250615eb2819efdd4524e94`；
- frame：320x240 PNG，SHA256
  `57580743a08a3f4ebdf57240cbcc997002ef63b7234531f946127f1495973f43`；
- QOM `/machine` 可读，包含 `soc`、AXP2101、FT5x06、I2S、panel；
- evidence ZIP 包含 serial、BLE peer log、frame、QOM 和 network evidence；
- stop `purge=0` 后 history 和 network evidence 仍可读。

## 公开固件下载修复

第一次六个下载全部 404，原因是当前社区版本 metadata 已改为：

```text
binFileName=<content-hash>.bin
download=https://m5burner-cdn.m5stack.com/firmware/<binFileName>
```

旧下载器继续拼接 `/community/.../version+1/bin/version+2.bin`。修复后：

- 优先使用合法 `binFileName`；
- 对旧 metadata 保留 legacy fallback；
- 对文件名做受限字符检查。

## 静态分析修复

真实固件暴露出三个通用差异：

1. classic ESP32 bootloader 在 `0x1000`，不是 `0x0`；
2. M5Burner 可能传播省略尾部 `0xFF` 的稀疏镜像；
3. OTA layout 中存在空 slot，不应使其他有效 app 整体失败。

`firmware_analysis.py` 现在：

- fallback 检查 `0x1000` bootloader；
- 根据 partition 最大 end 推导 2 的幂 flash size；
- 标记 raw size、declared size 和 `sparse_source`；
- blank app partition 标记 `present=false`，不合并其错误；
- 只要至少一个 app image 有效，整体仍可有效。

## 公开固件下载结果

| 设备 | 固件 | 版本 | bytes | 静态分析 |
| --- | --- | --- | ---: | --- |
| Core2 | Bruce for Core2 | 1.16 | 3948304 | PASS |
| CoreS3 | SecuriSuite | 1.0.0 | 16777216 | PASS |
| StickS3 | Bruce 1.15-m5stack-sticks3 | 1.15 | 4207120 | PASS |
| Cardputer | Bruce for Cardputer & ADV | 1.16 | 4153760 | PASS |
| NanoC6 | Evil-NanoC6 | v1.0 | 4194304 | PASS |
| Arduino Nesso N1 | Nesso_base | 1.1.0 | 1956432 | PASS |

这些结果只证明公开下载、镜像 header、partition table、app image 和 chip
匹配；应用启动和网络功能尚未运行。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | HCI app、runner、Device Service 代码完成；130/130 |
| download | `PASS` | 6/6 公开固件下载成功 |
| static intake | `PASS` | 6/6 ESP image/partition/app/chip analysis PASS |
| transport | `PASS` | Device Service 同实例 QEMU UART1 H4 |
| device_response | `PASS` | external peer connected |
| data_behavior | `PASS` | NUS write + guest receive + notify ACK |
| service evidence | `PASS` | serial/frame/QOM/peer/network/ZIP |
| public firmware runtime | `NOT RUN` | 尚未 boot 六个候选 |
| real hardware | `NOT RUN` | 无真机 |

## 风险与回滚

- 回滚 Device Service profile：
  `git revert 2048f085af8dca2c851978755676d153acb57c38`；
- 回滚下载/分析修复：
  `git revert f86101b64595a62c1f370a01355500dcd1519138`；
- Bumble sidecar 与 QEMU 均为 per-session 进程；
- 未执行真机烧录或不可逆操作；
- 下载的 BIN 只存在临时目录，不提交仓库。
