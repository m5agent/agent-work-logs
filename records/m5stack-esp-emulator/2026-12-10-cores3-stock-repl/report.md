# CoreS3 原厂启动菜单与 USB REPL

**Virtual-device validation**。固件来自 [CoreS3 设备目录](https://github.com/m5agent/m5stack-esp-emulator/blob/762f863c2da9ab41ba0fedeb65a7613443630d23/devices/esp32-s3/cores3/firmware.json)的 M5Burner UIFlow2 v2.5.5 原版合并镜像，SHA-256 为 `60441fe0dc16ab08865ad3cb4f83bd246a6efae61536103bd915109786bd3833`。Device Service 将 16,121,856 个原始字节原样写入镜像，再以 `0xff` 补到 16 MiB，SHA-256 为 `9867ac7fc10f1a419a932c8369c80dbae2aa88faa2d53f22e66dfb2c9620f091`。板型 `m5stack-cores3`，PSRAM 8 MiB，网络关闭。复现命令见下文。

## 改动前对照

平台 `762f863c2da9ab41ba0fedeb65a7613443630d23`，运行时源码 `7d29ed945cec3066def4c1d7b05c6375e34c40d4`，运行时二进制 `5bb9be98a923494385ab6bbfb7e6ce7889df20898ed7a94482c43259a91c32ba`。原版服务会话可出 320 × 240 `DEVELOP` 和 `APP. RUN` 画面，FT5x06 报告已随真实触摸被读取。`console` 和固定 USB Serial/JTAG 串流能看到 ROM 启动，菜单操作之后未出现 `>>>`。原版服务 USB REPL 判定为 **FAIL**。此前 WDT 工作用 UART0 和 USB Serial/JTAG 尝试 Raw REPL 也超时，见[历史记录](https://github.com/m5agent/m5stack-esp-emulator/blob/762f863c2da9ab41ba0fedeb65a7613443630d23/docs/evidence/2026-12-09-wdt-warm-reboot/README.md#uiflow2-twdt)。

同一镜像和运行时的定向 CLI 对照以 `--script` 在来宾 5.0 s 与 6.0 s 分别触摸 `(161,52)` 与 `(95,192)`，每次接触 120 ms。`--usb-host` 在 7.0 s 接入，枚举 `303a:811a`，配置 CDC-ACM 控制线，向 bulk OUT `0x02` 发送 `print("STOCK_MENU",21*2)`，bulk IN `0x82` 返回 `STOCK_MENU 42` 和 `>>>`。首条命令前未发送 Ctrl-C。该对照定位到服务缺少 USB OTG CDC 主机交互入口，FT5x06 触控、显示、固定 USB Serial/JTAG 控制器和原厂文件系统都可沿用。

## Device Service 复验

两次独立冷启动均为 **PASS**。使用运行时源码 `056cfcfa91bae0913aae136fa75857e1d2d86751`、构建二进制 `ed3e64aaa6dc9bc6650aff3dd750a69e3c8dc1673bbe310ac3a153e7e9d9e84f` 与 S3 ROM `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。两个 FT5x06 报告计数依序从 `1→3→5`，`APP. RUN` 帧的 SHA-256 为 `965b9084c41bc8165825587498e42df18375d4c6fff301aa8c3448842e0dd96f`。帧显示 `Ver: UIFLOW2 V2.5.5` 与 `RUN (ONCE)`。选择前未见提示符，第二次触摸后通过 USB OTG bulk IN 收到 `>>> `，执行 35 字节的命令后收到独立结果行并返回提示符。

```text
>>> print("CORE_S3_MENU_REPL", 21 * 2)
CORE_S3_MENU_REPL 42
>>>
```

切换时的 CDC banner 有缺字。该通道由每次 `transfer` 轮询，命令及结果完整。关闭虚拟 USB 后传输返回 409。同一会话先导出 10 成员 ZIP（含 CDC 串口、帧和 QOM），随后保留历史并释放 Flash 和 worker lease。停机后仍可读 CDC 串口，活动租约为 0。[两次复验的哈希与分步结果](evidence/summary.json)。

真机、浏览器 WASM 来宾及完整原厂应用为 **NOT RUN**。剩余五项为原版 SDK 绑定、控制器、ADV Unit、Core2 legacy setup/REPL 及完整 factory app。

## 复现命令

从设备目录下载固定 SHA 的原版。安装源码锁定的本地运行时，在独立 Device Service 循环执行设备回归脚本。变量依次指向该服务、控制凭据文件、原版 BIN 与证据输出目录。

```sh
python3 tests/firmware/cores3_stock_repl/run_service.py \
  --service "$DEVICE_SERVICE" --token-file "$DEVICE_SERVICE_TOKEN_FILE" \
  --image "$CORES3_STOCK_BIN" --out "$EVIDENCE_DIR"
```

[APP. RUN 来宾帧](evidence/app-run.png)经人工检查，无设备标识。会话标识、原始 ZIP 和其他帧保存在本地证据中，公开摘要保留成员计数与原件 SHA-256。回滚方式是保留当前基线的运行时锁与服务路由。该验收使用隔离实例。

首次平台门禁的 API 审计清单仍绑定旧 OpenAPI SHA-256，导致契约测试失败。已核对操作集合、更新清单摘要，并补齐观察页对 CDC 通道元数据的投影。

## 回归检查

平台 `2ac289caddf87e25b422d695e3dbfbba77597138`、运行时 `056cfcfa91bae0913aae136fa75857e1d2d86751`。最终设备回归脚本另跑两次，逐项验证 ZIP 内容哈希、串口留存和租约释放。同一运行时的 v2.5.3 归档 CLI CDC 对照也输出 `42`。

- Python 3.12.14 全量平台套件通过 2674 项，跳过 11 项。
- Node 20.20.2 `npm run --prefix platform/tests test:contracts` 通过。
- Rust 1.100.1 release workspace 通过 2323 项，`external_` 过滤 37 项。原生和 WASM Clippy 均通过。
- 覆盖、外设目录、profile、项目快照和 PR scope 检查通过。两份源码 diff 均通过空白检查。
