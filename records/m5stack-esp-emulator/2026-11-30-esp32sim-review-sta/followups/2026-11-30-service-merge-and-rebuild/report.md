# #238 合入与同源码控制固件重建

Device Service PR [#301](https://github.com/m5agent/m5stack-esp-emulator/pull/301) 的最终 head 是
`6b492c3b092abbefd16a1648d810b0f2f9a3a555`，合入提交为
`749c31562f44e750f8e91aa074ac47b0308b5e1d`。两个 CI 作业均通过。Python 3.12 本地全量
2,600 项中 2,589 项通过，11 项跳过。四个验证器、PR scope 和 diff 检查均通过。
Device Service 在公布所需特性的候选运行时上启用隔离夹具。合入保留已发布运行时的锁定版本，启用仍需发布包含此特性的 fork 运行时。

## 同源码重建

分诊只保留了证据摘要，原 Cardputer ADV 和 StopWatch 控制镜像已找不到。
根据用户确认，从仓库的 ESP-IDF 5.5.4 同来宾固件源码重建。原镜像 SHA-256 为
`f325f02e94da43ba9d70b10b8abcd3b05dbc73292d97f625125509d74f096cc4`
与 `102d7f2f8d193a0e237b91c2d56d2fbb6e390bbfa543b0abee1425c5b6f27781`。
固定时间和编译前缀映射后，两个重建哈希均与分诊摘要不同。

| 机型与构建目标 | 重建镜像 SHA-256 | 虚拟设备结果 |
| --- | --- | --- |
| Cardputer ADV · `s3-8mb-good` | `e39fd7cc919393b0994f61c55af7994139c1d63d49b2e99b9a0d8213ce55165e` | QEMU/esp32sim 各 9 项断言 PASS。WPA2、DHCP、DNS A/NXDOMAIN、HTTP GET/POST、TCP、UDP 和 MQTT |
| StopWatch · `stopwatch-setup-b` | `b0bd91871008355dde07a31f94ebb05f6b89c6d806f09bb3c584c9c4280e88d2` | QEMU/esp32sim 中来宾等待标记出现后 B 长按 2 秒，来宾报告 `SETUP_HOLD`，DHCP、DNS 和 HTTP GET 通过 |

SDK 为 ESP-IDF v5.5.4
`735507283d5b2f9fb363a1901172dbd9e847945d`。工具链为 Xtensa GCC 14.2.0，
esptool 为 4.14.0。复制提交 `6b492c3b092abbefd16a1648d810b0f2f9a3a555` 的
`tests/network/review_sta_controls` 到一个无空格的临时根目录，从已导出的 SDK 环境运行：

```bash
export SOURCE_DATE_EPOCH=1795651200 TZ=UTC
# Use canonical paths so the SDK, toolchain and project directory spellings match GCC.
work="$(pwd -P)"
sdk="$(cd "$IDF_PATH" && pwd -P)"
tools="$(cd "$IDF_TOOLS_PATH/tools" && pwd -P)"
for flag in file debug macro; do
  EXTRA_CPPFLAGS="${EXTRA_CPPFLAGS:-} -f$flag-prefix-map=$work=/build-env/work"
  EXTRA_CPPFLAGS="$EXTRA_CPPFLAGS -f$flag-prefix-map=$sdk=/build-env/esp-idf"
  EXTRA_CPPFLAGS="$EXTRA_CPPFLAGS -f$flag-prefix-map=$tools=/build-env/toolchain"
  EXTRA_CPPFLAGS="$EXTRA_CPPFLAGS -f$flag-prefix-map=$IDF_TOOLS_PATH=/build-env/idf-tools"
done
export EXTRA_CPPFLAGS
ONLY=s3-8mb-good,stopwatch-setup-b bash tests/network/review_sta_controls/build.sh "$work/output"
```

ESP-IDF 的构建定义用 `EXTRA_CPPFLAGS` 为目标编译器加选项。对两个目标的应用和
bootloader 编译数据库核对了三种映射。构建脚本使用对应 8 MiB 与 16 MiB 的
sdkconfig defaults，烧录布局为 `0`、`0x8000`、`0x10000`。运行记录使用
`tests/network/review_sta_controls/run_matrix.py`，以 `--runtime qemu-wifi`
和 `--runtime esp32sim` 分别测试同一批 BIN。保留夹具断言、输入状态、串口标记、停止前
ZIP 的哈希及停止后的 pcap 哈希。所有四次 pcap 隔离检查与会话清理均为 PASS。
[逐次控制固件证据](evidence/triage-control-rebuild.summary.json)

## StopWatch Demo Plus 保存快照

同一原版 BIN `606aac7831cb4ca2bd45fdac40f0755fc918d1c7772caeaafa7965ef72c64bac`
和原来保存的逐步界面判据，使用受管 Linux worker 的 QEMU 策略进行两次复审。
本地审查实例关闭提交与内容代理。两次均捕获 CPU1 interrupt watchdog panic，零 DHCP；
第一次确认 A+B 长按被接收，下一步画面检查未通过。独立复审均完成会话释放。

esp32sim 在原 BIN 的便携路径上，音频初始化触发 `StoreProhibited`。
将同一原 BIN 与 SHA-256 为
`6e1f5296e41a7f2a3ed94e2898d030e10d259cb6d9e2f0fbef90d6f6c87974fd` 的
原版 NVS 在独立会话前组合到已验证分区，再次观察到相同 panic。
在 `0x420caa18` 的 guest 指令向 `0x3ff1c050` 写入。
ROM ELF 的符号与该地址相符，为 `dsps_fft2r_w_table_fc32_1024_data`。
与 Espressif 的 FFT 初始化代码和该芯片 ROM 地址范围比对，支持 DSP 写只读表的判断。
本次未修改原 BIN 的应用区或改变 ROM 权限。两个运行时的来宾崩溃路径各自保留，
均未进入所要求的 StopWatch 应用 STA 流程。
[停止和崩溃证据](evidence/stopwatch-original.summary.json) · [ESP-DSP 源码](https://github.com/espressif/esp-dsp/blob/3c8ac0fdfec83740b783e200862c8d0c056de0ad/modules/fft/float/dsps_fft2r_fc32_ansi.c#L36-L89) · [ESP32-S3 技术参考手册](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf)

## 专用 native_sta_operation

在运行时映射开启的独立审查实例提交专用任务。使用仓库
`tests/network/native_sta_peers` 和 v5.5.4 重建的同一控制镜像
`f8f6c13c24a308090b4ee8f93eb2873ff3530bbb4532270f058047b237394a10`。
受管 worker 宣告 Linux 命名空间能力，专用 allowlist 会话创建被其凭据范围检查以
`403 scope_denied` 拒绝，未创建会话。macOS 实例报告
`PARTIAL / admission / worker_namespace_unavailable`。该专用合同要求 Linux 命名空间和
专用端点的应用证据，两个结果都未验证应用数据面。该任务的本地离线会话实际由默认
esp32sim 启动，已通过 Device Service 确认停止，Flash 已释放。
[专用任务证据](evidence/native-sta-operation.summary.json)

全部结果为 **virtual-device validation**。常驻配置和 Burner 提交流程未参与变更。

## Fork 回归门禁

以下使用 fork `m5/fix-issue-238` 提交 `7570431fe33b7ccf4fca816a230197d68b700120`。
原生服务候选二进制 SHA-256 为
`554785342c0b38c6eaf0eecb0830e6bc391bc9c8147490aaf1097c20431004c4`，
P4 二进制 SHA-256 为
`833b56b4666ce6e819146fc648a2d67c39cfeefb3afaa4d338b98e81451a0f42`。

- Fork 的 release 工作区测试通过 2,047 项。与 fork 的 CI 相同，命令包含
  `--include-ignored --skip external_`，共过滤 34 项。原生及 WASM Clippy 通过。
- ESP32-S3、C3、C6、P4 的四个 hello 哨兵与 Pocket Tank 和基线的指令计数、串口摘要匹配。
  CoreS3 15/15、Cardputer ADV 11/11。StopWatch 板卡套件 18 项通过，保留 1 项既有文档
  问题，示例的扬声器 API 回调重新开启了该示例刚关闭的音频电源。
- Tab5 的 `run_all_tab5.sh` 和 `check_tab5.py` 最终退出 0，25 项 PASS，
  1 项已知文档编译缺陷、2 项无对应文档草图。采用哈希匹配的 stock UIFlow2、Maker Fighter
  和可取回的探针，以及已公开归档的同源文档镜像和恢复的探针重建。原套件的部分预构建
  BIN 已丢失，具体替代哈希记录在表中。第一次运行的主机时限为 150 秒，重试延长
  主机时限并保留来宾时长。SDK USB MSC 首次使用较新的 Arduino 构建，仅完成控制端点
  枚举。使用固定 M5Stack Arduino 3.2.5 对应的探针重试，以相同 2 秒插入动作和
  4 秒虚拟窗口完成 MSC 枚举与扇区 4 读回，复验通过。
- Nesso N1 LoRa 配对与隔离对照分别收到有序 14 个和 0 个 payload。相同最终
  二进制通过全部 24 款默认 esp32sim Wi-Fi 板及 PaperColor 的同来宾数据面控制。
  StopWatch 不输入与 ADV 离线分别报告 `NOT_USED`，隔离与清理检查通过。

[逐板数据面](evidence/esp32sim-boards-final.summary.json) ·
[Tab5 输入身份](evidence/tab5-inputs.summary.json) ·
[完整回归](evidence/fork-regression.summary.json) ·
[会话清理](evidence/cleanup-summary.json)

回归完成后已推送 fork 分支，并读回同一个完整提交 SHA。主分支集成由维护者执行。
[分支](https://github.com/m5agent/esp32sim/tree/m5/fix-issue-238)

同源码控制验收已通过。整个 issue 仍开放，原 StopWatch 应用快照与专用 Linux STA
应用断言保留未完成状态。先前 10 项保存任务结果仍在原报告。
[原报告](../../report.md)
