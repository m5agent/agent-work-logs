# CoreS3 Dual Kmeter 可选接入

浏览器和原生模拟器虚拟设备验证。fork 候选 `7bd924f90c6a259bdf1a7df9064d0aabc814897a`，来源基线 `c725503807a458cb817bfe980c787e9f6b15fa3d`。单会话在 CoreS3 M-Bus GPIO12/11 安装地址 0x11 的 I²C 温度设备。原始 CoreS3 UIFlow2 组合固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49` 和官方 Blockly Code Preview Python `6765c65ac5e3a6219d762fe2cbc4639301714719646a79b115cc794e2b44fb37`。

工作台代码候选 `fa18230757b80e96e54f9f451a3dfd8041615c55`。本地导出用运行时清单声明加入 fixture，WASM `2ed014d6aef8309ad309b05352f846dd7c3a7d486050fc5f9341099b858b8bea`。通过实际工作台的启动环境、载入例程按钮、Run 和温度输入，客体屏幕先后显示 23.5、-12.34、87.65。Interrupt 确认，Worker 1→0。空总线对照运行相同源字节，客体报原始 `OSError: 259` 后正常 Stop。候选需要正式导出锁定支持该附件的运行时，GitHub Pages 未测。[工作台摘要](workbench.summary.json)

## fork 回归

- 编译运行 `ESP32SIM_ROM_DIR=<roms> cargo test --release --workspace -- --include-ignored --skip external_`，2048 通过、0 失败。先补齐固定 P4 二进制依赖与 MicroPython fixture，再运行完整基线。
- 原生与 WASM Clippy 按 CI 命令通过。原生 Cargo 记录一条现有 manifest unused-dependency 警告。
- 四个哨兵 `hello`、`c3-hello`、`c6-hello`、`pocket-tank` 各三组。对照与候选的来宾指令数和串口摘要逐组一致。[三个哨兵](sentinels.summary.json) · [Pocket Tank](pocket-tank.summary.json)
- CoreS3 15/15，Cardputer-ADV 11/11。Tab5 检查 25 PASS、2 NOT RUN、1 DOCS-DEFECT、0 FAIL。Tab5 初次因旧路径的输入序列移除而停止，随后用已归档的 `mic-play.txt`（SHA-256 `1cf95d3efb7ed139f3ca5d131807d7c7fe19de29dd5e89dff0cf9f724325261c`）原样重放并通过检查。[Tab5 结果](tab5.summary.json)

CoreS3、ADV 与 Tab5 回归使用原生模拟器 CLI。浏览器实际例程验证使用独立本地静态导出。未测物理温度或射频模型。
