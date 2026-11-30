# Tab5 实时编程与 CoreS3 触摸复验

2026-11-30 · virtual-device validation

- Tab5 官方 v2.5.4 经 USB Serial/JTAG REPL 运行原 UI 测试，通过 GT911 点击及界面重绘。旧镜像另行通过原 esp-emu/GDB 流程。[证据](evidence/188-tab5.summary.json)
- CoreS3 官方 v2.5.3 应用运行原 M5Switch Python，点击原生面板的实际可见开关中心时顺序触发两次事件。浏览器路径仍待复验。[证据](evidence/273-cores3.summary.json)

[复现](report.md) · [机器记录](run.json)

[后续浏览器与外设候选复验](./followups/esp32sim-candidate/)
