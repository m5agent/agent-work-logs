# CoreS3 Ultrasonic-I2C 和 Relay 工作台候选

浏览器 WASM 虚拟设备验证。fork 分支候选为 `m5/fix-issue-browser` 的 `589abbe50d634b9bd2920b777b5775b1a488e11f`，基于当时的合并 milestone `95c38ee42a52d3523b1e11aae1b9506383a16d39`。本地工作台候选 `e3e5beaa87f6c6c913c628fd11fcbb55df229af5` 使用固定 Rust 1.99.1 构建的 WASM `848b483d483655f3415a15373faa1ead08ec90b76dc72f5777c768c43ae92770`。上传时按原始完整固件摘要启用当次会话的附件。

- Ultrasonic-I2C 原 Arduino 固件为 `0bb888aeb6fdde9200b7f81ab15ea314d75303ed6917aea58ff2a507c195e221`。例程经实际 Port A GPIO2/GPIO1 控制器读写地址 0x57，工作台距离输入经同一外设的转换时序送达。连续画面读数为 1000.00、321.00 和 1777.00 mm。该次最终回执记录 13 次事务、18 个读字节和 7 个写字节。同页停止再启动恢复 1000 mm，未发送额外的距离命令。[官方例程](https://docs.m5stack.com/en/arduino/projects/unit/unit_ultrasonic_i2c)
- Relay 原 Arduino 固件为 `a645e2a79947a01227c69ee565545838722ef0ebd7805d15705039bddcef84ca`。在原生画面 (144,122) 两次按下和释放，Port B GPIO9 输出低、高、低，计数 0、1、2。来宾实际画面依次为 Open、Closed、Open。三次独立会话都正常停止并释放 Worker。[官方例程](https://docs.m5stack.com/en/arduino/projects/unit/unit_relay)

fork 工作区 2,056 项通过，原生和 WASM Clippy 全部通过。四个哨兵各三次的指令数和串口 SHA 与控制一致。原生 CoreS3 15/15、ADV 11/11，Tab5 25 PASS、两项固定文档无例程、一项已知文档语法缺陷。Tab5 从已完成的原板型运行后恢复网络段，使用固定的 ESP-Hosted SDIO 对端。初次 Pocket Tank 启动缺本地锁定模型资源，恢复同文件后六次复跑通过。工作台 Python 2,600 项执行、11 跳过，Node 合约和四个验证器通过。

复验用 `platform/tools/bootstrap_browser_runtime.py` 构建该 fork commit，并用 `platform/tools/build_public_site.py` 导出。保持固件字节不变，通过浏览器工作台上传，然后使用距离滑块或原生屏幕。实测帧和协议采样摘要见运行收据。该分支候选、本地工作台、既有公开 Pages 和实体硬件分开计数。当前 #307 继续固定合并 milestone。其他附件与对端仍由 #255 跟踪。

[机器可读收据](run.summary.json) · [候选 fork 提交](https://github.com/m5agent/esp32sim/commit/589abbe50d634b9bd2920b777b5775b1a488e11f)
