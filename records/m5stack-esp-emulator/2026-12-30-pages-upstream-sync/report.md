# Pages 工作台更新与核验

## 目标与改动

[公开主线](https://github.com/m5agent/m5stack-esp-emulator/tree/24d6a1869dae9edda65c89b4db2e971450bace2f) 已同步新的 esp32sim，发布前的浏览器页面仍返回 `34bbe61f3d6f1f06a0e7b1b77314521205d61a97`。本次从该主线重新构建并部署，检查线上页面是否使用 `ae609f38055f7944609a2bb8a48d1eac38beb343` 并能完成实际设备交互。没有修改构建门槛或另行发布源码。

## 构建与静态文件

[正式发布流程](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/52711832864) 的触发参数如下。该命令会重新发布，只用于说明本次操作。复核历史结果请查看对应运行及产物。

```sh
gh workflow run public-site.yml -R m5agent/m5stack-esp-emulator --ref main \
  -f publish=true -f reuse_verified_runtimes=false \
  -f base_path=/m5stack-esp-emulator/ -f service_url=''
```

Xtensa 与 RISC-V 运行时构建、站点构建和部署均成功。部署于 2026-12-30T11:31:35Z 完成。对照 Actions 的 SHA-256 校验两个归档，再按清单逐项校验预览包的长度和 SHA-256。清单从 `ea0f8183e882d8514d2ecf02f565e41f36328fe6b33ecd8d4eb91af37f3fa6bb` 变为 `49b08a433253e3ae5331772358952bb026076786ba93f2dbc6bac0d44053ec6f`。8 个文件变化，含 esp32sim、C61 及浏览器绑定信息，无清单项删除。产物未内置固件，服务地址为空。

HTTPS 读取 [Pages 清单](https://m5agent.github.io/m5stack-esp-emulator/public-site-manifest.json) 并与发布包按字节核对。再获取全部变化项和其余关键入口、运行时与索引，共 30 项。线上 esp32sim WASM SHA-256 为 `ff9dd1e47d958895d7f05c6352283733b85ef6d0487b7a068b63514a7347d796`。完整列表见 [HTTPS 摘要](evidence/live-summary.json) 和 [发布摘要](evidence/hosted-summary.json)。其余文件只在包内逐项验证。

## 浏览器实际运行

全部功能结果均属 virtual-device validation。在上述源码版本按 [发布流程](https://github.com/m5agent/m5stack-esp-emulator/tree/24d6a1869dae9edda65c89b4db2e971450bace2f/.github/workflows/public-site.yml) 安装浏览器测试依赖，使用 Node.js 26 和 Chrome。运行时以各自清单 SHA-256 为准。预发布候选包与线上产物的清单不同，二者 esp32sim WASM 一致。候选包的 22 个交互用例、键盘和摄像头均通过，[单独记录](evidence/local-1-summary.json)。

以下命令从项目根目录运行，浏览器路径由环境提供。若站点版本已变化，可在隔离静态服务器上使用当次发布包和相同的基础路径。

```sh
export M5_BROWSER_SITE='https://m5agent.github.io/m5stack-esp-emulator/'
out="$(mktemp -d)"
M5_BROWSER_EVIDENCE="$out/k132" node platform/tests/test_public_cardputer_k132_keyboard_guest.mjs esp32sim
M5_BROWSER_EVIDENCE="$out/boards" node platform/tests/test_public_esp32sim_board_guest.mjs core2 sticks3 cardputer-adv
```

- 线上 Cardputer K132 使用固件 `220add58feadeb6087593bf9e6c078e51a3541a0c6b80be8460559d51db12fd8`。键盘和指针各覆盖 56 个按键的按下与释放，从 `K132_MATRIX_READY` 到 `K132_MATRIX 224 ()`，中断后收到 `KeyboardInterrupt`。
- Core2 触控 (160, 183)、StickS3 按键 GPIO 11、Cardputer-ADV 矩阵键输入均产生计数和释放响应，帧哈希变化。Cardputer-ADV 另检查 11 个键盘用例。停止后所有上述运行的目标 Worker 计数均为 0。
- 打开 [AtomS3R-CAM](https://m5agent.github.io/m5stack-esp-emulator/?device=atoms3r-cam&mode=browser&engine=esp32sim&autostart=0)，在浏览器中选择本地 AtomCamJanken 0.7.6 文件（SHA-256 `f2b72f338a43b0718ee51a773d20e7d9c631bd8985893a150c2b3d26816df6d6`），点击启动。使用浏览器 Worker 消息观测串口和摄像头数据包，阻止跨源请求及服务 API 调用。运行时 Flash SHA-256 为 `6c20eb1d56e2ebbcb0393f04dc5aa8d5d6bb37fb0c92fe6ffe5b97ac2904f507`。串口给出 `SELFTEST category: one, score: 0.999965`、`CAMERA_OK sensor_pid=0x9b`、`JANKEN ready`，后续结果为 `label=no_hand`。自检输出和无手画面推理分别记录，未验证真实手势。停止后目标 Worker 和 iframe 均为 0。

[线上交互摘要](evidence/live-1-summary.json) 逐项记录固件、实际输入、运行时和清理结果。

## 发布检查与独立诊断

[汇总及原始报告哈希](evidence/gate-summary.json) 覆盖托管环境的 122 项。默认 esp32sim 的 50 项全部通过。独立 QEMU-WASM 诊断首轮为 70 PASS、2 FAIL。两项失败均为 UIFlow 编辑器，属于非阻断诊断。托管浏览器为 159.0.8154.59。用原发布包在本地 Chrome 159.0.8154.113 [串行复测](evidence/replay-summary.json)，核对用例脚本、固件、设备配置、ROM、WASM 和清单身份。

| 设备 | 托管首轮 | 独立复测 |
| --- | --- | --- |
| StampPLC | UIFlow 编程启动期间崩溃 | 64 项检查通过 |
| StickC Plus2 | 硬件复位后等待新 UIFlow 启动超时 | 64 项检查通过 |

两次复测都见到 `M5_UIFLOW_WORKBENCH_READY`、编辑器程序输出、绘图和复位后新控制台的程序输出。目标 Worker 清理通过。复测命令中 `M5_PUBLIC_SITE` 指向解压的已核验发布包，`M5_WASM_CHROME` 指向 Chrome，输出使用仓库忽略的独立目录。

```sh
export M5_PUBLIC_BASE_PATH=/m5stack-esp-emulator/ M5_PUBLIC_UI=1
export M5_WASM_GPU=hardware M5_QEMU_READY_TIMEOUT_MS=600000 M5_QEMU_BUTTON_HOLD_MS=250
mkdir -p .work
out="$(mktemp -d .work/pages-replay.XXXXXX)"
for model in stamplc stickc-plus2; do
  M5_QEMU_DEVICE="$model" M5_PUBLIC_QEMU_OUT="$out/$model" node platform/tests/test_public_uiflow_guest.mjs
done
```

首轮失败原因未定位。浏览器补丁版本和并行负载有差异，现有数据无法归因，也未重跑整套托管环境。复测前一次本地命令把输出指向测试工作目录之外，被脚本在启动浏览器前拒绝，改至忽略目录后执行。

## 范围和恢复

上述证据是摘要。删去本机目录、临时地址、会话标识和完整日志，保留原始报告的哈希与公开产物编号。实机、物理摄像头、云端及原生服务均为 NOT RUN，本次只检查静态浏览器环境。如需回退，选用保留的前一版发布包，按上一版清单核验后通过 Pages 流程重新部署，回读清单与版本并复跑交互。
