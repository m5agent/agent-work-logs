# StackChan、Nesso N1 与 Cardputer 板级兼容性

本记录使用原生 esp32sim 虚拟设备。应用复验经 Device Service 启动，帧、输入、串口和控制器快照取自同一会话。归档保留 ZIP、串口与帧的 SHA-256；原始 Flash、会话标识和完整日志留在运行侧。回归用原生 CLI 和各板已有检查器。没有使用浏览器或物理板。

原始固件来源、用户输入和第一轮参考记录见 [开放 Issue 分流报告](../2026-11-30-esp32sim-open-issue-triage/report.md)。固件上传前核对原始镜像 SHA-256。在分流记录使用末尾 `0xff` 填充的例子，复验核对同一填充后 SHA-256。执行后先取证据 ZIP，再以保留记录、释放可写 Flash 的选项结束会话。

## #223 StackChan

UserDemo 1.6.0 和 GPT 1.8.11 启动后用 ESP-IDF SPI3 主机和硬件片选写 LCD。基线只处理 SPI2 的 LCD。SPI 跟踪显示 DMA 已送出事务，板模型遗漏了 SPI3 的 LCD 路由。让经过 GPIO matrix 的 SPI3 时钟、数据和片选到达同一个面板，同时保留无 SD 配置的 SPI2 软件片选路径。BianLian 使用 SPI2，是原镜像兼容对照。参见 [StackChan 的 SPI 初始化](https://github.com/m5stack/StackChan/blob/94856a77/firmware/main/hal/board/stackchan.cc#L564-L594)。

UserDemo 和 GPT 分别运行 361.021 秒和 361.098 秒，各只有一次 ROM 启动，USB 串口未出现 BREAK 或 InstrFetchProhibited。两次 Start 前后帧摘要不同，FT6336 在会话内分别累计 12,971 和 17,600 次报告读。两个镜像均复放第 70 秒和第 170 秒的中心触摸，坐标 (160,120) 在欢迎页的两个按钮之外。追加在第 185 秒对 Start 的触摸 (230,186) 用于测试实际页面行为。早期约 39 秒的崩溃在分流已消失；I²C ISR 修复的上游来源是 [ESP-IDF 09fb236c](https://github.com/espressif/esp-idf/commit/09fb236cda71a7f67a33631a907b738dc41cba22)。

## #216 Nesso N1

Meshtastic 2.7.20 和 RFID 2.7.21 日志中的 “port 1” 是扫描器的 WIRE 枚举，实际走 C6 HP I²C0，SDA GPIO10、SCL GPIO8。基线逐一收到十个无设备地址的 NACK 后，旧 IDF I²C 驱动请求发送总线恢复时钟。控制器原先没有完成恢复，使 `SCL_SP_CONF.SCL_RST_SLV_EN` 一直为 1。控制器现在在配置更新时锁存脉冲数和分频，经过模拟时钟后清除状态。相关驱动路径见 [ESP-IDF v5.3.2 I²C](https://github.com/espressif/esp-idf/blob/v5.3.2/components/driver/i2c/i2c.c#L658-L725)。

两个原镜像均进入应用界面。复放 Meshtastic A 按住、A 点击和 B 点击，均获 API 接受，后两次观察到帧内容变化。独立的按钮示例在 PI4IOE 输入寄存器低两位看到 A 的 `3→2→3`、B 的 `3→1→3`，并在串口报告四个按下和释放事件。触摸回放的 Bruce 1.15 进入 UI，输入获接受，本轮即时前后帧相同。Launcher 3.0.0 启动 UI 后进入熄屏状态，未见同一断言。独立复验在第 105 秒触摸 (65,64) 将画面由 0 个非黑像素恢复到 6,678 个。

Launcher 2.6.6 仍出现 `xTaskPriorityDisinherit`（130 秒内 11 次），界面绘制和重启交替发生。分流跟踪中 InputHandler 与 loopTask 分属释放者与持有者，符合 [M5GFX #416](https://github.com/m5stack/M5GFX/pull/416) 对 Nesso N1 触摸总线的互斥使用修正。尚未从 2.6.6 原包确定精确库构建身份，保留该版本为 FAIL。RFID 镜像报告外接 PN532Killer 未初始化，本次未测外设及实际读卡。

## #236 Cardputer K132 和 ADV 对照

M5GFX 先下拉读取 GPIO5/6 和 GPIO8/9。GPIO5/6 双高才执行 VAMeter 探测，仍为 Cardputer 时再按 GPIO8/9 双高判断 ADV。GPIO 被配置为输入下拉时，框架可以通过开漏输出的高锁存值释放引脚。原模型仍回读高输出，掩盖下拉。更改只在有对应证据的 K132 启用开漏回读。两个原始镜像（0.10 和 0.11）在 K132 上记录 `board_M5Cardputer`，NVS `board:14`；同一 0.11 镜像在 ADV 记录 `board_M5CardputerADV` 和 `board:24`。三组画面均有内容。Adversary 仍在 K132 和 ADV 的外接 Wire0 路径记录 `ESP_ERR_INVALID_STATE`，本次空载 G1/G2 端口验证未覆盖真实外设。参见 [M5GFX 0.2.28 检测](https://github.com/m5stack/M5GFX/blob/0.2.28/src/M5GFX.cpp#L2583-L2663)、[GPIO 初始化](https://github.com/m5stack/M5GFX/blob/0.2.28/src/lgfx/v1/platforms/esp32/common.cpp#L542-L611) 和 [K132 原理图入口](https://docs.m5stack.com/en/core/Cardputer)。

## 复现与回归

- 以 [run.json](run.json) 的源码树为基线，检查设备运行时补丁 SHA-256 并应用 `scripts/esp32sim-service-control.patch`。构建命令为 `cargo build --locked --release --target aarch64-apple-darwin -p esp32sim --bin esp32sim --bin esp32sim-p4`。本轮显式使用 `CARGO_PROFILE_RELEASE_LTO=off`、`CARGO_PROFILE_RELEASE_CODEGEN_UNITS=16`。
- 按所列固件 SHA 选取压缩包内的合并镜像；用 `POST /api/v1/artifacts`、`POST /api/v1/firmware`、`POST /api/v1/sessions` 在相应设备、`runtime=esp32sim`、空白初始 Flash 副本上启动。复放输入并读取 `frame.png`、USB Serial/JTAG 与 `qom-snapshot`；最后取 `/evidence` 并用 `DELETE ...?purge=0&retain_flash=0` 停止。
- 第一个候选的通用开漏回读产生 BianLian 黑屏和 ADV 红外回归。第二个候选保留无 SD 的 SPI2 路径后，BianLian 仍黑，CoreS3 SD 示例在规定第 4.5 模拟秒仍显示第一张图。把开漏回读收窄到 K132 后，BianLian 恢复，CoreS3 同一 SD 固件和 FAT32 镜像在第 4.5 模拟秒显示预期的第二张图。保留早期结果和对照。
- CoreS3 15/15、ADV 11/11、Nesso 11 个文档例程和 stock REPL 均通过，Nesso power-1 保留 DOCS-DEFECT。StackChan 首轮录音使用 997 Hz 替代源，检查器要求 548 Hz；按 548 Hz 重跑后成功。四个 sentinel 分别交替运行三次，指令数、串口 SHA 和退出码逐项一致。
- 以锁内 fork 单独重建的 Device Service 也得到相同 A/B 输入位与四个 guest 标记。主平台 Python 3.12 / Node 22 运行 2,598 项，11 项跳过，零失败；快照和相关校验通过。
- 回归执行、版本和待完成项见 [run.json](run.json) 以及 [证据摘要](evidence/)。
- 回滚通过撤回本次板级提交或服务补丁，并以先前的锁定运行时重建。常驻服务未切换。


## 回归补验与交付

- 最终 K132 文档 10/10，另外 stock UIFlow2 的界面、输入和 REPL 成功。StackChan 25 个可执行案例通过，nfc-2 保留 DOCS-DEFECT。CoreS3 与 ADV 分别维持 15/15 和 11/11。
- Tab5 检查器记录 25 PASS、1 DOCS-DEFECT 和 2 NOT RUN。音频原例中的 `##include` 是保留的文档缺陷。固定文档没有独立 RS485 或 UIFlow2 板例程，两个 stock UIFlow2 固件的启动和 REPL 已执行。
- Tab5 复用了初次完成的用例。Maker Fighter 首轮在宿主 150 秒上限时只运行了 3.349 个来宾秒。后续给宿主 720 秒，保持原定来宾时长和输入，三个 HID 用例均通过。Arduino ESP32 3.3.13 重建的 USB SDK 例在基线和候选均未完成枚举。以 M5Stack Arduino 3.2.5 和相应 P4 SDK 从已归档源码重建后，两条路径均在原 4 个来宾秒内完成枚举、READ(10) 与扇区 4 校验。编译使用已安装的 RISC-V 工具 2610 与 esptool 5.3.1。
- [Nesso A/B 服务 PR #302](https://github.com/m5agent/m5stack-esp-emulator/pull/302) 以 `f523825a38206945a5e024ac5c87216592670a34` 通过 platform-contracts 和 network-namespace-policy CI 后并入。新 head 以锁内运行时再次得到四个来宾串口标记及 PI4IOE 两组输入位。前一阶段的应用复验使用 `cbfe7e085b0b590087a0bb54ac01c2bcd05ca2b0` 的服务，运行时覆盖为候选 fork 源码。
- [回归状态及版本](evidence/regression.summary.json)、[Tab5 用例与摘要](evidence/tab5.summary.json)、[最新服务按键证据](evidence/shipping-verified-nesso-keys.summary.json)。

- release Rust workspace 2,049 通过、零失败，另 34 个 opt-in 外部用例经 `--skip external_` 过滤。缺少 P4 固件的首轮失败已保留，补取并校验固定固件后重跑。原生和 WASM Clippy 均通过。最终主仓 Python 3.12 运行 2,600 项，11 跳过、零失败，四项生成物校验及 diff/PR 范围检查通过。
- fork [m5/fix-issue-boards](https://github.com/m5agent/esp32sim/tree/m5/fix-issue-boards) 已推送到 `d9f3d0392318aa10b6c18c039ade372fdc328286`，候选执行提交的源码树与此分支头相同。分支待协调合入，所有执行使用独立运行环境。
