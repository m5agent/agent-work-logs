# ESP32-C6 Wi-Fi 与断电复位复验

执行日期 2026-12-10，时区 UTC+08:00。平台基线为
`762f863c2da9ab41ba0fedeb65a7613443630d23`。两组原生 Device Service
运行分别绑定 esp32sim `7d29ed945cec3066def4c1d7b05c6375e34c40d4`、
`0d4c09a983eb3737a9d4431f6806921b6445f481`，使用同一平台控制补丁、
匹配 ROM 与板型配置。二进制 SHA-256 分别为
`3ef748bd9bab92deda03ea781a4d02eaca139d2d78ebd2c4f587d411c4847a7a`、
`32783a5cfa2f56c4fb9d83736cae020d6e9e505660fda7f4cd934a5fdc49a9df`。

## RUNTIME-12 软复位

NanoC6 官方 v2.5.5 镜像 SHA-256 为
`7f7026279984787095c5a9d5a0d8dc77bcc8fa18f2c3919ef173ca7e825219b9`，
实时编程会话镜像为 `48071928567eed0d067d5d2cca3c95b652811a332f9d81fe681505099b68f43d`。
基线冷启关联并得到 DHCP ACK。来宾调用 `machine.reset()` 后，ROM 报 `SW_CPU`。
虚拟 AP 应答了 75 个 probe request，来宾 RX DMA 未交付对应 probe response，
仍将两个 beacon 写入旧 ring 的描述符。没有第二轮 auth、association 或 DHCP。

ESP-IDF 的 `esp_restart_noos()` 先脉冲 `MODEM_RST_CONF`，再执行 CPU-only
复位。原模型处理了该寄存器的 BLE 位，Wi-Fi MAC 与基带复位位没有副作用。
全芯片复位已走共享的 AP 清理。修复后，`RST_WIFIMAC` 清除 MAC 寄存器、DMA ring
指针和待处理事件，沿用共享 AP 清理消除旧关联与排队帧。`RST_WIFIBB` 清除基带
寄存器及频道切换进度。独立 CPU-only 复位的外设作用域由测试锁定。
[ESP-IDF v5.5.5 复位入口](https://github.com/espressif/esp-idf/blob/v5.5.5/components/esp_system/port/soc/esp32c6/system_internal.c)
· [寄存器定义](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32c6/include/modem/modem_syscon_reg.h)
· [模型补丁](https://github.com/m5agent/esp32sim/commit/0d4c09a983eb3737a9d4431f6806921b6445f481)。

候选的第一次 `SW_CPU` 启动取得一轮新的 auth、association response、DHCP
DISCOVER/OFFER 和 REQUEST/ACK。来宾串口由基线的 `C6_AFTER_WIFI False`
变为 `C6_AFTER_WIFI True`，复位前后均为 `cloud_egress=granted`，真实 broker
均返回 `20020005`。Nesso N1 的原版 UIFlow2 v2.5.5 也通过默认网络冷启、
DHCP 和匿名 MQTT 探测。匿名连接被 broker 拒绝鉴权，完整云应用会话尚待验收。

首版候选 `d93bae27…` 的四个 P4/C6 sidecar golden 报表丢失了 RX ring 建立前的
累计观测计数。最终候选保留这些宿主计数，MAC 和关联状态仍按复位语义清理。

## RUNTIME-13 断电复位

Nesso N1 使用既有 API-01 固件
`7a2295b3d4e23f2591bf20207860275a4269879def774a9299150b3a0d974162`，
在基线上完成 14 次热复位，随后经主机 `POST /sessions/{id}/reset` 得到
`WARM_BOOT count=14 raw=1 idf=1 store=00000000`。C6 原先保留两块 SRAM，
并在主机断电复位时沿用 LP 外设。候选对 `RST_POWERON` 清零 HP SRAM/LP SRAM、
更新对应代码页版本并重建 LP 外设。两台候选来宾分别完成 14 次热复位，断电后
首条均为 `WARM_BOOT count=0 raw=1 idf=1 store=00000000`。Rust 回归以非零
STORE7 和计时器状态区分 scope，并检查 Flash 存储与 warm SRAM 延续。
[C6 TRM §8.1](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf#page=305)
· [S3 断电对照](https://github.com/m5agent/agent-work-logs/blob/56734fe44cafdd43e8eb76f093aee4810aee0c0b/records/m5stack-esp-emulator/2026-12-10-stopwatch-reset-review/report.md)。

## 重跑方式

1. 从平台固定树创建隔离 Device Service，分别用基线和候选 lock 执行
   `scripts/bootstrap-esp32sim-runtime.py --with-c6 --rom-dir "$ROM_DIR"`。
   设备清单的 v2.5.5 镜像可直接下载并按摘要核对。原生对照的运行时 CLI 增加
   `--debug wifi-frames --debug net` 观察 MAC DMA、AP 和 DHCP。
2. 通过 `firmware/import` 注册官方镜像，以 `program_mode=uiflow-live`
   创建会话，传入 base firmware ID 和 SHA，使用默认网络。首个 `/program`
   等到 `network.WLAN(network.STA_IF).isconnected()`，记录 IPv4 租约，
   向官方 MQTT broker 发送匿名 MQTT 3.1.1 CONNECT，读取四字节 CONNACK，
   然后调用 `machine.reset()`。等待本会话新 ROM banner 和 REPL marker，
   用 `GET /program` 的当前 execution ID 提交相同网络探针。要求复位计数
   从 0 到 1，并以复位边界分割 Wi-Fi 帧和 DHCP 事件。
3. 依照平台的 `tests/firmware/warm_reboot/README.md` 使用原 API-01 ESP-IDF
   v5.5.5 镜像。保持矩阵会话运行，核验 `WARM_DONE`、14 次热复位和首次
   evidence ZIP，调用 `POST /sessions/{id}/reset`，读取首个新 `WARM_BOOT`。
   所有会话在导出 ZIP 后请求 `DELETE /sessions/{id}?purge=0`，确认 stopped。
4. 用平台的 `tests/firmware/nanoc6_zigbee/run.py run-service` 及
   `tests/firmware/nanoc6_ble_link/run_service.py --encryption`
   重跑配对生命周期、匹配与不匹配 LTK。按各夹具 README 构建输入。
   验证命令与结果见 [run.json](run.json)。

设备地址、会话标识及网络地址已从提交记录中移除。协议计数、标准响应码、
输入哈希和证据 ZIP 哈希保留于[摘要](evidence/reset-summary.json)。

## 验收边界

C6 STA 重关联、DHCP 和断电复位通过 virtual-device validation。RUNTIME-12 的
鉴权云应用会话、RUNTIME-13 的 P4/classic 断电域及物理硬件均为 NOT RUN。
当前交付是候选分支。回滚时恢复平台 pin 到上一运行时并重新构建。
