# 合并验证

## 目标和版本

在不改变启动镜像、网络准入或原有 CDC 通路的条件下更新 [运行时](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97)。原生基线为 `ec3a2252ede545a4be35c2979c0c40387a25f02d`，首次集成为 `6b89d1e8004d09f1a6a2320ddc8613b3bb266364`，最终服务为 `e2d5e0d4c783dfc75d46540a72ea8d45b09076ae`。原生串口补丁 SHA-256 为 `f933d1aef36af10832015d259951295bf6a52639d8f09d859a724433f326eace`。两种可执行文件及逐板 ROM、输入、Flash 见[固件与运行时表](evidence/uiflow.summary.json)。原生平台和浏览器 WASM 分开验证，[浏览器记录](../2026-12-28-browser-bmi270-rwbt/README.md)使用独立运行时。

## 同一份 BIN 用于不同设备

首次并发回归中出现 409 firmware_device_mismatch。用 A 导入、B 导入、再以 A 的编号启动 A，在 Atom Matrix 与 v1.1、StickC Plus 与 SE、AtomS3R CAM 与 M12 三组上均稳定复现。原厂和上传入口会创建固件清单，旧实现按补齐后的字节摘要给出同一个编号，后一次导入会重写清单的目标设备。

保留先导入设备的原 ID。发生跨板冲突时，新编号由固件类型、板型和镜像 SHA-256 一起确定。固件字节摘要、板型检查和显式基础镜像的校验仍独立执行。清理 Flash 缓存时按镜像摘要统计仍在使用它的清单。执行中的 stdin 和中断继续绑定执行编号，在控制台监控读取耗时较长时最多等待一秒取得锁，再次核对编号，避免向已结束的任务发送输入。单测用 100 毫秒观察过程复现原先的 50 毫秒等待不足，未直接测量首次 Fire 中断的持锁方。

三对设备均在 A、B 导入后按 B、A 反序启动，再重启隔离服务，沿用原编号重复一次。12 个会话的同 VM 运算、串口、循环中断、恢复、stdin 和证据校验全部通过。每对两个方向均验证跨板误用仍返回 409。[交叉测试摘要](evidence/bindings-summary.json)与[首轮问题](evidence/uiflow.initial.summary.json)分别保留。另一次 6 台同时启动在两个入口均通过。

## 应用和工作台

按[复测说明](code/UIFlow.md)使用独立服务启动原厂镜像，再导入相同 BIN。按设备实际 console、UART0、USB CDC 或 USB Serial/JTAG 通路运行，使用 sys.modules 保存单次标记。首次执行返回 42，串口读取同一变量得到 43，循环收到 KeyboardInterrupt，恢复得到 45，stdin 得到 46。停止前按会话校验证据包，并用 purge=0 停止。日志、设置页、配对码、设备标识和内部路径均省略。

最终两条入口各 40 款通过，另含一次 CoreS3 云启动。Fire v2.6 两次初测在观察期内尚未见到 1883 请求，保留[最初观察](evidence/uiflow.attempts.json)并单独补测。合计 83 个会话的串口、ZIP、停止和释放检查都通过。每条入口 39 款有运行前后 DHCP ACK，Tab5 由固件报告 STA 已连接。每条入口 38 款有 1883 端口请求获准，Atom Echo 和 AtomU 没有对应云端规则，Tab5 部分 443 请求被原策略拒绝。获准不保证业务操作成功。CoreS3 三种入口都在运行代码前观察到配对字段和六位数字，仅保留识别结果。未绑定真实账号。

Chrome 原生工作台单独执行按钮点击、键盘输入、循环中断和恢复，检查代码窗口及串口视图，并核对取证 ZIP 中的原始通道。最初 Tab5 的 USB 尚未枚举就结束了等待，单独重测通过。早期配对识别器依赖不全，初次结果保留，离线复核后又重新启动完成观察。详见[浏览器摘要](evidence/workbench-summary.json)。

[初版原生结果](evidence/initial-apps/README.md)和[最终原生结果](evidence/native-apps/README.md)分别记录同版固件的虚拟时间、复位、串口、控制器与帧证据。两轮中 #496、#497 通过，#490 与 #495 仍失败。五个未提供官方参考镜像的目录项列在逐板结果的 unsupported 中。

## 平台检查与回退

Python 3.12，Node 22。执行 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`、`npm run --prefix platform/tests test:contracts`，以及 runtime_coverage、peripheral_catalog、qemu_profiles、project_snapshot 的 --check。首次全套回归中的 Tab5 SD 单测模拟记录遗漏 firmware_id，触发完整性检查。仅修正测试输入，保留原有断言。重跑共 2752 项，其中 9 项跳过，无失败。见[分轮记录](evidence/contracts-summary.json)。回退时保留现有用户数据，切回先前成套运行时和服务补丁。跨板编号可能需要用原始 BIN 重新导入。
