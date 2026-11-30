# 正式 Pages Cardputer-ADV 显示与键盘回归

浏览器 WASM 虚拟设备验证。生产工作流 `46360148857` 部署主库 `ed2db6c9f12716bc15d3f9f57e869f671588e480`。正式清单 SHA-256 为 `1ebb8ce6fe5bef5372fd3ec9f06f94b9fd581291150e54fcf0d8e1aa594f1543`。使用 esp32sim fork `4cbb3e94091442386cea09aa2f1287725c1b995e` 和 WASM `d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42`。

- Arduino 原 Display 固件 SHA-256 `cc1b3e5868feb075e2ec8a5e7211897e8ae1c9635f5d072442ef007273c2a968` 在真实来宾显示画面并产生后续更新。
- Arduino 原 Keyboard 固件 SHA-256 `f7edb36bb3662506853773399467841a55bef3d3e16cc3469bc821b4ad7638bf`。在普通工作台向键盘输入 A、B、C、Delete、Enter。Worker 收到 Fn 按下、Backspace 按下、Backspace 抬起、Fn 抬起。真实画面提交 `ab`。两份 Arduino 固件均没有原 StampS3 板型报错或除零。
- 使用固定 ADV UIFlow2 组合镜像 `b6255f6af5ad10236380eae09a76b44ca174b5c4de391aef16413bdc590952bd` 运行原轮询和回调例程。轮询输出 `a` 与 `b`，回调输出 `97 a`、`98 b` 和 `10`。两次均收到编辑器中断确认。每个回放结束后，Worker 数量从 1 降至 0。

Chrome 加载实际 GitHub Pages URL，选择 Cardputer-ADV 与 esp32sim 后分别上传两个原 Arduino 合并 BIN。UIFlow2 使用固定工作台镜像和原源码字节。留存实际协议输入、帧摘要和串口输出。物理设备未执行。

[检查摘要](run.summary.json) · [生产工作流](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46360148857) · [工作台改动 PR #298](https://github.com/m5agent/m5stack-esp-emulator/pull/298)
