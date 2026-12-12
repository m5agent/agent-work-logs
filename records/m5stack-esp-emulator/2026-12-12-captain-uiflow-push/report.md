# Chain Captain 云下发与串口对照

## 已复现的症状

官方 Chain Captain UIFlow2 v2.5.5 下载镜像的 SHA-256 为 `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6`。补齐到 16 MiB 后为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。原生运行时为 esp32sim `97e7279cff7cd802bd469f2a207a80d252a8adba`，二进制 SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`。

| 现象 | 归因与证据 |
| --- | --- |
| ROM banner 和早期日志重复 | 基线默认日志中 ROM banner 两份，UART0 和 USB Serial/JTAG 各一份。运行时 stderr 只有一个 ROM reset-vector 入口。串口修复使默认日志与 UART0 相同，USB 单独可读。 |
| 857 ms I²C 提示 | 每个物理输出源各输出一次。ESP-IDF 查询尚未注册的驱动句柄时报告此错误，固件调用方随后初始化总线。板型在 GPIO3/2 接入 M5PM1、M5IOE1、RX8130、BMI270 和 ES8311。该提示后原版来宾正常联网、处理下发并绘图。 |
| `/res/res.json(-2)` | 原版资源清单的首次读取。合成 `file_op=5` 后出现该日志，固件随后生成清单、下载资源并通过来宾内字节校验。 |
| `esp-tls` 连接重置 | 默认策略只给该镜像 MQTT 1883。受控 `file_op=8` 使用 `uiflow2.m5stack.com:443`，原版来宾三次收到 RST。未列出的域名解析到模拟 DNS 地址，其出站 443 同样拒绝。公开生产端点仍需真实任务的 URL 证据。 |

[ESP-IDF I²C 驱动](https://github.com/espressif/esp-idf/blob/v5.5.5/components/esp_driver_i2c/i2c_master.c) · [UIFlow2 资源文件说明](https://uiflow-micropython.readthedocs.io/en/develop/quick-reference/resource-files.html)。

## 复现

1. 在独立 Device Service 通过 `POST /api/v1/artifacts`、`POST /api/v1/firmware` 和 `POST /api/v1/sessions` 载入官方合并镜像，使用 `device_id=chain-captain`，让服务选择默认受限 Wi-Fi。对测试运行时设置 `ESP_EMU_DEBUG=net` 以获得 DNS 与 TCP 决策。使用 `GET .../network`、`GET .../serial`、`GET .../crash` 和候选证据 ZIP。
2. 在隔离测试进程内，将该会话允许的 MQTT 1883 宿主 socket 接到本地 MQTT fixture。fixture 发送 CONNACK 和 SUBACK，随后往该来宾的 file 订阅发送 MQTT PUBLISH。固件继续使用自己的 Wi-Fi、TCP、MQTT 消息解析、TLS 和 VFS。分别下发 `file_op=8`，填写 `taskId`、`pkg_sn`、`url`、`size`、`sha256`、`run_mode=once`、`expiresAt`。首个 URL 是 `https://uiflow2.m5stack.com/robots.txt`。第二个是保留拒绝的 `https://static-cdn.m5stack.com/robots.txt`。HTTPS 默认端口为 443，由消息 URL 决定主机和路径。
3. 在测试服务上通过临时 operator policy 精确允许 `uiflow2.m5stack.com:443` 与 `httpbingo.org:443`。首个探针从模拟器 RST 变为 TCP 建连及 TLS 字节返回，宿主请求该路径返回 404。未放行的 CDN 对照仍被拒绝。
4. 给 `file_op=5` 的资源清单填入 `fileList`，包含 `devicePath=/flash/res/`、`name=push-fixture.txt`、HTTPS URL、字节数及 MD5。资源是 ASCII `UIFlow resource fixture\n`，URL 为 `https://httpbingo.org/base64/<base64 resource>`。再用 `file_op=8` 指向相同服务上的合成代码，填写对应 SHA-256 和长度。来宾脚本检查文件内容，再写入纯绿画面。

```python
assert open('/flash/res/push-fixture.txt').read() == 'UIFlow resource fixture\n'
import M5
M5.Lcd.fillScreen(0x00ff00)
print('UIFLOW_URL_FIXTURE_PASS')
```

候选帧的 57,600 像素全部是 RGB `(0, 255, 0)`。已在候选取得证据后以 `purge=0` 停止会话并释放 Flash。

## 边界

真实任务的主机和路径来自云端 JSON 或资源清单。源码下发要求 HTTPS 和 SHA-256，资源下载支持清单指定的 HTTP 或 HTTPS 并核对 MD5。历史会话只有 MQTT DNS 固定结果与 ESP-IDF 串口时戳，缺少下载 URL、数据包和连接决策。默认策略仍使用已登记的精确主机和端口，原镜像和可执行 Flash 测量参与授权。真实云下发端到端、物理 I²C、音频与浏览器来宾均为 NOT RUN。回滚串口修复可还原平台单一提交。
