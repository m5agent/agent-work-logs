# Atom Lite 和 StickS3 的浏览器复测

本次 virtual-device validation 使用提交 `27b21beffa91a003b900f1945756ab876cbec2e6` 的完整静态导出。两份未经修改的合并 BIN 通过工作台的本地文件入口加载。浏览器默认选择 esp32sim，两个设备都启用了 JIT。配套 JSON 记录运行时、ROM、固件输入、运行时 Flash 和资源清单的 SHA-256，以及每次停止后的清理结果。

## 复现方法

1. 校验本次站点的 `public-site-manifest.json` 及其中的 WASM 摘要。将完整导出挂载到隔离站点的 `/m5stack-esp-emulator/`。使用 Chrome 的新浏览器上下文，按 JSON 中的 `launch_query` 打开设备，保留默认引擎。
2. 选择本地文件，选取对应输入摘要的原始合并 BIN，点击开始。比对工作台显示的输入及运行时 Flash 摘要。采用 `platform/tests/test_public_esp32sim_board_guest.mjs` 中的观察方式记录 Worker 的串口、帧、灯光和输入事件。帧摘要取自 `#rawFrameCanvas` 导出 PNG 后的二进制内容。时间、帧数及瞬时读数可能随运行变化。
3. Atom Lite 使用 4 MiB Flash。等待至少 16 秒来宾时间，检查 BLE、Bluetooth、Free heap 和 Commands 等串口字段。随后观察到发动机关闭、起动、怠速和短时加油阶段，RGB 数据出现绿色和熄灭状态。该模型的 1 × 1 帧对应指示灯。
4. StickS3 使用 8 MiB Flash 和 8 MiB PSRAM。等待说明页稳定后，聚焦模型，依次按下并释放 A、B、B。每次按住至少 0.25 秒来宾时间，释放后至少观察 2 秒。GPIO 11、12、12 各有按下及释放。页面依次经过设置、振动计和转速计。振动计显示 0.08 mm/s RMS、0.003 g。本次来宾观察到 49.4 秒，未出现传感器无实时数据警告。启动期间另有六次 PHY 校准超时警告。
5. 各自点击停止，确认状态已停止。通过 Chrome DevTools Protocol 的 `Target.getTargets` 统计 esp32sim Worker，两个用例各从一个降至零，页面残留 iframe 为零。

本项只验证这两个固件的浏览器启动和上述可观察行为。物理传感器精度、射频、蓝牙对端通信与配对均为 NOT RUN。本机 Device Service 和 UIFlow 云端功能另行验证。
